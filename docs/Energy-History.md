# Energy history

EMS-ESP stores the energy counters of the heating system once a day, at local midnight, so it can show day, month and year bars on the Dashboard's Energy Use card. This page describes the data and how to read and change it through the API.

## What is stored

The history is a fixed-size file on the gateway (`/energy_history.bin`, about 32 KB) with up to 366 days and 60 months. Boards with 4 MB flash have a 64 KB filesystem and keep 32 days and 24 months (about 4 KB); a file with other sizes, for example after moving a file between boards, is recreated. It needs the clock to be set (NTP or the thermostat), and is only created once one of the counters below has a value. If none is found, the log says once "No energy counters found, history idle".

Each day stores the cumulative value of 18 counters (in 0.01 kWh). A bar is the difference between two stored days, so the history keeps working when the gateway is off for a while: the bar after a gap covers all missed days and is marked with `g`.

The first reading is stored right away as the end of the day before, so Today keeps counting across a restart, and the first day bar covers the part of the day after the history started. A month is stored at the first midnight of the next month. Until then the month view shows the running month, from the last stored month (or the start of the history) to the live counters.

| Slot | Counter (device / entity) | Notes |
| --- | --- | --- |
| `compr_total` | boiler `nrgconscomptotal` | heat pump module: `elheat` + `dhw/eldhw` |
| `boost_total` | boiler `auxelecheatnrgconstotal` | |
| `supp_total` | boiler `nrgsupptotal` | heat pump module: `nrgtotal` |
| `compr_heat` | boiler `nrgconscompheating` | heat pump module: `elheat` |
| `boost_heat` | boiler `auxelecheatnrgconsheating` | |
| `supp_heat` | boiler `nrgsuppheating` | heat pump module: `nrgheat` |
| `compr_dhw` | boiler `dhw/nrgconscomp` | heat pump module: `dhw/eldhw` |
| `boost_dhw` | boiler `dhw/auxelecheatnrgcons` | |
| `supp_dhw` | boiler `dhw/nrgsupp` | heat pump module: `dhw/nrg` |
| `solar` | solar `energytotal` | |
| `cons_total` | boiler `nrgconstotal` | |
| `meter_total` | boiler `metertotal` | heat pump module: `metertotal` |
| `gas_heat` | boiler `gasmeterheat` | gas used for heating, where reported |
| `gas_dhw` | boiler `dhw/gasmeter` | |
| `nrg_heat` | boiler `nrgheat` | calculated from burner modulation, needs the nominal power set; not on heat pump boilers |
| `nrg_dhw` | boiler `dhw/nrg` | as above |
| `meter_heat` | boiler `meterheat` | not on heat pump boilers |
| `meter_dhw` | boiler `dhw/meter` | as above |

The heat pump module counters are only used when the boiler doesn't have that counter itself. A counter that wasn't reported when a day was stored has no value for that day, instead of a spike of its lifetime total.

## Reading the history

With an API key (Read is enough):

```bash
curl -H "Authorization: Bearer emsesp_..." http://ems-esp.local/api/system/history
curl -X POST -H "Authorization: Bearer emsesp_..." -H "Content-Type: application/json" \
  -d '{"value":"month"}' http://ems-esp.local/api/system/history
```

The value is `day` (the default), `month` or `year`. `year` returns the month bars; the Web UI adds them up per year. On the console use `call system history month`.

The Web UI reads the same data from `GET /rest/energyHistory?period=day|month|year&n=14`, where `n` (1 to 366) limits the number of bars. This needs a Web UI sign-in; API keys only work on `/api`.

```json
{
  "counters": ["compr_total", "boost_total", "...", "meter_dhw"],
  "present": ["compr_total", "supp_total", "solar"],
  "period": "day",
  "unit": "kWh",
  "days": 28,
  "months": 3,
  "points": [
    { "i": 1, "d": 20261204, "p": 20261203, "v": [9.5, 0.5, 31.2, "..."], "cop": 3.12 },
    { "i": 2, "d": 20261206, "p": 20261204, "g": true, "v": [19.1, "..."] },
    { "i": 3, "d": 20261207, "p": 20261206, "x": true, "v": [0, "..."] },
    { "t": "today", "d": 20261208, "p": 20261207, "v": [3.2, "..."] }
  ]
}
```

| Field | Meaning |
| --- | --- |
| `counters` | the slot names, in the order of each point's `v` |
| `present` | slots with a value above 0 in the last stored day, to know which views make sense (heat pump, gas or both) |
| `days`, `months` | how many days and months are stored |
| `points[].d` | end date of the bar (`YYYYMMDD`, local time); for months the last day of that month |
| `points[].p` | date of the previous stored sample, where the bar starts |
| `points[].v` | kWh per slot for that bar |
| `points[].cop` | supplied heat divided by compressor and booster electricity, when there was electricity use |
| `points[].g` | the bar covers more than one day (days were missed), or a month bar isn't exactly one calendar month |
| `points[].s` | month bar that starts mid-month, because the history started then (month view only) |
| `points[].x` | the day is hidden, see below; its values are 0 |
| `points[].t` | `today` for the running day since the last midnight (day view), `month` for the running month (month view); these bars end at the live counters |

## Hiding a day

A counter that was reset or changed on the boiler can show as one huge bar. Hide that day instead of deleting the whole history:

```bash
curl -X POST -H "Authorization: Bearer emsesp_..." -H "Content-Type: application/json" \
  -d '{"value":"exclude 20261128"}' http://ems-esp.local/api/system/history
```

The answer is `{"ymd":20261128,"excluded":true}`. The same command shows the day again (`"excluded":false`). A hidden day is also left out of its month and year bars. The stored counters aren't changed. In the Web UI an admin taps the day bar. Needs an admin or a "Read and Write" API key; otherwise the answer is `admin only`, and a date that isn't stored gives `day not found`.

## Deleting the history

`{"value":"reset"}` deletes the whole history. It can't be undone; download it first from the Energy Use card (CSV) if you want to keep the values. A new history starts with the next counter reading. Needs an admin or a "Read and Write" API key. From a Web UI sign-in it asks for the password again (HTTP 428), like a factory reset. In the Web UI it is under Settings > Firmware > Restart / Reset.

## MQTT

Publish the value to `<base>/system/history`, for example `month` or `exclude 20261128`. The answer goes to `<base>/response`. MQTT only runs system commands when "Commands received over MQTT" is set to "Everything", in the MQTT settings.
