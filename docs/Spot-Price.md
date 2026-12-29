# Spot Price

Spot Price fetches today's hourly electricity prices for your region and can apply a Profile when a price rule (a scenario) matches, for example lower the hot water temperature in the most expensive hours. It is off by default, and is found under **Modules → Spot Price** (admins only). Most 4 MB builds don't have it.

The prices come from [energy-charts.info](https://www.energy-charts.info/) (Fraunhofer ISE), a free third-party service. If it is down there are no new prices, and the gateway can't do anything about that.

## Check the connection from your browser

This is the address the gateway uses:

```
https://api.energy-charts.info/price?bzn=<region>&start=<date>&end=<date>
```

Replace `<region>` with the region from the Spot Price page and both dates with today's date as `YYYY-MM-DD`. For the Netherlands on 29 December 2026:

<https://api.energy-charts.info/price?bzn=NL&start=2026-12-29&end=2026-12-29>

or from a command line:

```bash
curl -v -m 20 "https://api.energy-charts.info/price?bzn=NL&start=2026-12-29&end=2026-12-29"
```

No account or key is needed. A working answer is JSON text with the fields `unix_seconds`, `price` and `unit`.

| In the browser | What it means |
| --- | --- |
| Prices are shown, but the gateway can't fetch them | The problem is between the gateway and the internet. Check its DNS server and gateway address, a firewall, ad blocker or VLAN that blocks it, and that its clock is right (NTP). If the browser needed more than about 8 seconds, the service is slow and the gateway gave up waiting |
| It keeps loading, or times out | The service is down, or your network or provider can't reach it. Try again on a phone with Wi-Fi off: if that fails too, it's the service. Just wait, the gateway keeps trying |
| An error such as 404 or 503 | The service works but has no prices for that region and day, or has a problem of its own |

Use a device on the same network as the gateway for the first test, without a VPN.

## Error messages

When a fetch fails, the log has one warning, `Spot Price fetch failed: …`, and the Spot Price page shows the same reason:

| Message | Meaning |
| --- | --- |
| `connection failed` | No connection to the server: no internet, DNS, a firewall, or the server is down. Also when its certificate isn't accepted, for example because the gateway's clock isn't set |
| `no valid response, 0 bytes, timed out` | Connected, but the server didn't answer in time. Usually the service is overloaded |
| `no valid response, … closed by server` | The server ended the connection without a usable answer |
| `no prices for NL on 2026-12-29 yet` | The server has no prices for that region and day (HTTP 404) |
| `HTTP 503 Service Unavailable` | The server answered with an error, shown as it was received |
| `JSON parse error`, `empty price array`, `hours are missing` | The answer was incomplete or not in the expected format |

## When prices are fetched

- about a minute after a restart
- when Spot Price is turned on or the region is changed, unless today's prices for that region are already stored
- just after midnight, for the new day
- with the **Fetch Now** button
- every 15 minutes after a failed fetch, until one works

Prices don't change during the day, so a failed fetch does no harm while today's prices are stored. The Dashboard card then shows no warning, only the Spot Price page does. Without today's prices, the card shows `Prices Out of Date` or `Fetch Failed` with the reason, and the scenarios wait until the prices are in. The settings of your heating stay as they are.

## Settings

| Setting | Meaning |
| --- | --- |
| Region | The bidding zone, such as `NL`, `DE-LU` or `SE3` |
| VAT % and Markup | Added to the market price to get closer to what you pay: price × (1 + VAT / 100) + markup. The markup is per kWh and VAT isn't added to it, so enter it including VAT |
| Shadow Mode | Only logs which scenario matches, without applying its Profile. A good way to start |

The service gives prices in EUR/MWh; EMS-ESP shows them in EUR/kWh. Regions with prices per 15 minutes are averaged to 24 hourly prices.

## Scenarios

A scenario is a rule with a Profile. Create the Profile first. EMS-ESP checks the scenarios every hour, and after new prices are fetched, from top to bottom. The first one that matches is used.

A scenario matches when **all** the criteria you turn on are met:

| Criterion | Matches when |
| --- | --- |
| Days | It is a weekday, a weekend day, or always |
| Price Under / Price Over | The price now, with VAT and markup, is below or above this value |
| % Under / % Over Day Average | The price is more than that much below or above today's average |
| Among Lowest / Highest N Hours | This hour is one of the N cheapest or most expensive of the day |
| Conditions | Up to 4 comparisons with EMS-ESP values, such as a room temperature |

The Profile is applied once, when the matching scenario changes, not again every hour. When no scenario matches, nothing is changed back. So end the list with a scenario without criteria that applies your normal Profile. There can be up to 10 scenarios.

The preview at the bottom of the page shows which scenario matches for each hour of today. It uses the current values for the conditions, so later hours can turn out differently.

## API and MQTT

`GET http://ems-esp.local/api/price` gives the current values, and a single one can be read with for example `/api/price/current`:

| Field | Meaning |
| --- | --- |
| `status` | `ok`, `stale` (no prices for today), `error` (no prices at all, and the fetch failed) or `disabled` |
| `current`, `next` | The price of this hour and the next, per kWh. `next` is empty in the last hour of the day |
| `average`, `min`, `max` | Of today |
| `rank` | 1 for the cheapest hour of the day, 24 for the most expensive |
| `last_scenario`, `last_profile` | The scenario that matches now and its Profile, also in shadow mode |

`/api/price/info` also has `hours`, the 24 prices of the day. Over MQTT the same values, without `hours`, are published to `ems-esp/price_data` every hour and after each successful fetch.
