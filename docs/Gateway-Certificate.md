# Gateway certificate

A gateway certificate shows that a gateway was made by BBQKees Electronics. EMS-ESP checks it on the gateway itself,
without a network connection.

**It is only a label. EMS-ESP works the same with every status**, also on boards you built yourself.

Builds without a BBQKees public key (`src/core/gateway_keys.h`) can't check certificates and show no status.

| Status | Shown as | Meaning |
| --- | --- | --- |
| `verified` | Verified BBQKees Gateway | The certificate is valid and belongs to this gateway |
| `unregistered` | BBQKees Gateway (not yet registered) | The gateway has a BBQKees ID but no certificate, for example because it was sold before there were certificates |
| `unverified` | Unverified hardware | Anything else, such as a board you built yourself or a gateway from another seller. It doesn't mean that something is wrong |

For questions about the hardware, contact the seller of the gateway. Problems with the firmware can be reported by everyone.

## Where to find it

- Web UI: Status > Hardware, and the short summary on the Help page
- API: `gateway_status` and `gateway_model` in `/api/system`
- Console: `show system`

## Asking for a certificate

A gateway you already own may show "BBQKees Gateway (not yet registered)". Everything works without a certificate, but you
can ask for one:

1. As admin, go to Status > Hardware in the Web UI and copy the whole Hardware line, for example
   `BBQKees Electronics E32V2.2 rev.2.2/2024073`.
2. Find the factory MAC address of the gateway: click the Add button next to Gateway Certificate. If it isn't shown there,
   run `show system` on the System Log page and copy the "Base MAC Address". Don't use the MAC address on the Network page,
   with Ethernet that is a different one and the certificate would be refused.
3. Send the Hardware line, the MAC address and your order number to BBQKees Electronics, through their
   [contact page](https://bbqkees-electronics.nl/contact/).
4. You get one line of text back. Add it as described below.

## Adding a certificate

A certificate is one line of text that starts with `EMSESP-GW1|` and only works on the gateway it was made for. It can
be added in three ways:

- Web UI, as admin: Status > Hardware, the Add button next to Gateway Certificate
- Console, as admin: `call system gatewaycert <certificate>`, or the same command through the API. It isn't accepted over MQTT or Modbus
- Serial console over USB, without a login: `set gatewaycert <certificate>`. It answers with `Gateway: verified <model>` or
  `Certificate refused: <reason>`

A certificate that isn't valid is refused, and the one that was saved stays. It is kept after a firmware update and a factory
reset, and isn't part of a system backup. After erasing the whole flash chip it has to be added again.
