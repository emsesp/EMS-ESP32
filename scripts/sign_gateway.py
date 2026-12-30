#!/usr/bin/env python3
"""
Makes the certificate that shows a gateway as verified in EMS-ESP.

A certificate is one line of text for one gateway:
  EMSESP-GW1|<factory MAC>|<model>|<hardware revision>|<batch>|<signature>
The signature is ECDSA P-256 over SHA-256 of everything before the last |, as r and s in base64url without padding.
src/core/gateway_certificate.cpp checks it on the device, with the public keys in src/core/gateway_keys.h.

The private key comes from the EMSESP_GATEWAY_KEY environment variable, either the PEM text or the path to the PEM
file. Never use the firmware signing key.

Keep the list of MACs private, also the input and output of sign-batch. The factory MAC of an ESP32 may be writable,
so a public list helps someone make a copy that matches a certificate.

  python3 scripts/sign_gateway.py genkey <key.pem>             create a new key
  python3 scripts/sign_gateway.py pubkey <key.pem>             print the public key for gateway_keys.h
  python3 scripts/sign_gateway.py sign --mac A4:CF:12:34:56:78 --model E32V2 --rev 2.0 --batch 2024074
  python3 scripts/sign_gateway.py sign-batch <in.csv> <out.csv>  columns mac,model,rev,batch, adds certificate
  python3 scripts/sign_gateway.py verify <certificate>         check against the keys in gateway_keys.h
"""

import argparse
import base64
import csv
import os
import re
import sys
from pathlib import Path

from sign_firmware import _crypto, _key_lines, _keys_in, _private_key, known_public_keys, public_key_bytes

KEYS_HEADER = Path(__file__).resolve().parent.parent / "src" / "core" / "gateway_keys.h"
FORMAT = "EMSESP-GW1"
MODELS = ("S3", "E32V2", "E32V2.2", "S32", "E32")  # as in System::getBBQKeesGatewayDetails()
COLUMNS = ("mac", "model", "rev", "batch")


def load_key():
    value = os.environ.get("EMSESP_GATEWAY_KEY", "").strip()
    if not value:
        raise ValueError("no signing key, set EMSESP_GATEWAY_KEY")
    key = _private_key(value.encode() if "-----BEGIN" in value else Path(value).expanduser().read_bytes())
    if public_key_bytes(key.public_key()) in known_public_keys():
        raise ValueError("this is a firmware signing key, gateways need their own")
    return key


def normal_mac(mac):
    mac = mac.strip().upper()
    if not re.fullmatch(r"[0-9A-F]{12}|[0-9A-F]{2}([:-][0-9A-F]{2}){5}", mac):
        raise ValueError(f"'{mac}' is not a MAC address")
    return re.sub("[:-]", "", mac)


def sign(key, mac, model, rev, batch):
    from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature

    if model not in MODELS:
        raise ValueError(f"model '{model}' is not one of {', '.join(MODELS)}")
    if not re.fullmatch(r"[0-9]{1,2}\.[0-9]{1,2}", rev):
        raise ValueError(f"revision '{rev}' is not like 2.0")
    if not re.fullmatch(r"[0-9]{1,8}", batch):
        raise ValueError(f"batch '{batch}' is not a number of at most 8 digits")

    hashes, _, ec = _crypto()
    text = "|".join((FORMAT, normal_mac(mac), model, rev, batch))
    r, s = decode_dss_signature(key.sign(text.encode(), ec.ECDSA(hashes.SHA256())))
    raw = r.to_bytes(32, "big") + s.to_bytes(32, "big")
    return f"{text}|{base64.urlsafe_b64encode(raw).decode().rstrip('=')}"


def is_valid(certificate, public_keys):
    hashes, _, ec = _crypto()
    from cryptography.exceptions import InvalidSignature
    from cryptography.hazmat.primitives.asymmetric.utils import encode_dss_signature

    if not re.fullmatch(
        FORMAT + r"\|[0-9A-F]{12}\|[0-9A-Z.]{1,12}\|[0-9]{1,2}\.[0-9]{1,2}\|[0-9]{1,8}\|[0-9A-Za-z_-]{86}", certificate
    ):
        return False
    text, signature = certificate.rsplit("|", 1)
    raw = base64.urlsafe_b64decode(signature + "==")
    der = encode_dss_signature(int.from_bytes(raw[:32], "big"), int.from_bytes(raw[32:], "big"))
    for public_key in public_keys:
        point = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(), b"\x04" + public_key)
        try:
            point.verify(der, text.encode(), ec.ECDSA(hashes.SHA256()))
            return True
        except InvalidSignature:
            pass
    return False


def genkey(path):
    _, serialization, ec = _crypto()
    path = Path(path).expanduser()
    pem = ec.generate_private_key(ec.SECP256R1()).private_bytes(
        serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    with os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "wb") as f:  # never overwrites a key
        f.write(pem)
    print(f"Key saved to {path}. Keep it secret and keep a backup")


def sign_batch(key, in_file, out_file):
    rows, seen = [], set()
    with open(in_file, newline="", encoding="utf-8-sig") as f:
        reader = csv.DictReader(f)
        if not set(COLUMNS) <= set(reader.fieldnames or ()):
            raise ValueError(f"{in_file} needs the columns {','.join(COLUMNS)}")
        for row in reader:
            try:
                values = [(row[c] or "").strip() for c in COLUMNS]
                values[0] = normal_mac(values[0])
                if values[0] in seen:
                    raise ValueError(f"MAC {values[0]} is in the list twice")
                seen.add(values[0])
                rows.append([*values, sign(key, *values)])
            except ValueError as e:
                raise ValueError(f"{in_file} line {reader.line_num}: {e}") from e
    # only written if every row is good, and only for the owner
    with os.fdopen(os.open(out_file, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w", newline="") as f:
        csv.writer(f).writerows([[*COLUMNS, "certificate"], *rows])
    print(f"{len(rows)} certificates saved to {out_file}. Keep this file private")


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("genkey", "pubkey"):
        commands.add_parser(name).add_argument("key")
    one = commands.add_parser("sign")
    for column in COLUMNS:
        one.add_argument(f"--{column}", required=True)
    batch = commands.add_parser("sign-batch")
    batch.add_argument("in_file")
    batch.add_argument("out_file")
    commands.add_parser("verify").add_argument("certificate")
    args = parser.parse_args(argv)

    try:
        if args.command == "genkey":
            genkey(args.key)
        elif args.command == "pubkey":
            print(_key_lines(public_key_bytes(_private_key(Path(args.key).expanduser().read_bytes()).public_key())))
        elif args.command == "sign":
            print(sign(load_key(), args.mac, args.model, args.rev, args.batch))
        elif args.command == "sign-batch":
            sign_batch(load_key(), args.in_file, args.out_file)
        else:
            keys = _keys_in(KEYS_HEADER.read_text().split("GATEWAY_PUBLIC_KEYS", 1)[1])
            if not keys:
                raise ValueError(f"there are no keys in {KEYS_HEADER.name} yet")
            if not is_valid(args.certificate, keys):
                raise ValueError("NOT valid")
            print("valid")
    except FileExistsError as e:
        print(f"{e.filename} already exists", file=sys.stderr)
        return 1
    except (ValueError, OSError) as e:
        print(e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
