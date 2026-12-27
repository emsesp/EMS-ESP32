
# Modified from https://github.com/ayushsharma82/ElegantOTA
#
# This is called during the PlatformIO upload process, when the target is 'upload'.
# Use the file upload_cli.py for manual uploads outside PIO, the upload itself is done there for both.
#
# To use create a pio_local.ini file in the project root and add the following:
#  [env]
#  upload_protocol = custom
#  custom_emsesp_ip = ems-esp.local
#  custom_username = admin
#  custom_password = admin
#
# and
#  extra_scripts = scripts/upload.py
#
# Prefer a numeric IP over .local - mDNS (especially under WSL2) adds latency
# and can stall on IPv6 before falling back to IPv4.

import os
import sys

Import("env")

sys.path.insert(0, os.path.join(env.subst("$PROJECT_DIR"), "scripts"))
try:
    import upload_cli
except ImportError:
    env.Execute("$PYTHONEXE -m pip install requests requests_toolbelt tqdm termcolor")
    import upload_cli


def on_upload(source, target, env):

    # make sure we have set the upload_protocol to custom
    if env.get('UPLOAD_PROTOCOL') != 'custom':
        upload_cli.print_fail(
            "Please set upload_protocol = custom in your pio_local.ini file when using upload.py")
        return 1

    try:
        username = env.GetProjectOption('custom_username')
        password = env.GetProjectOption('custom_password')
        emsesp_ip = env.GetProjectOption('custom_emsesp_ip')
    except Exception:
        upload_cli.print_fail('Missing settings. Add these to your pio_local.ini file:\n\ncustom_username=username\ncustom_password=password\ncustom_emsesp_ip=ems-esp.local\n')
        return 1

    firmware_path = str(source[0])
    with open(firmware_path, 'rb') as firmware_file:
        firmware = firmware_file.read()

    # EMS-ESP only accepts a recovery image below the normal minimum firmware size when the name contains "recovery"
    fw_name = env.GetProjectOption('custom_fw_name', '')
    filename = f"{fw_name}.bin" if fw_name else os.path.basename(firmware_path)

    # PlatformIO's output pipe turns every \r into a new line, so draw the bar straight on the terminal
    try:
        terminal = open('CON' if os.name == 'nt' else '/dev/tty', 'w')
    except OSError:
        terminal = None  # no terminal (CI), the bar goes to stderr
    try:
        return 0 if upload_cli.upload(emsesp_ip, username, password, filename, firmware, terminal) else 1
    finally:
        if terminal is not None:
            terminal.close()


if env.get('UPLOAD_PROTOCOL') == 'custom':
    env.Replace(UPLOADCMD=on_upload)
