# Weekly switch program (RC300 family)

UI800, RC300/RC310 and BC400 thermostats have a weekly program per heating circuit with up to 6 switch points a day. EMS-ESP reads it from telegrams 0x02C3/0x0449 (level program) and 0x0683/0x068D (absolute temperatures). Hot water (0x02FF) and the circulation pump (0x0309) have the same kind of program.

RC200, CW100, CR120 and CR50 (RC100 model, as at 0x18) have a heating circuit program with a fixed pattern of three heating periods a day: points 0, 2 and 4 start heating (shown as `comfort`), points 1, 3 and 5 start setback (`eco`). Only the times can be changed:

- a write must name the mode the point already has, e.g. `mo 0 06:00 comfort` or `mo 1 22:00 eco`
- the times of a day must go up from point 0 to 5, so when moving several points, write them in an order that keeps it that way
- writes are refused until the whole week has loaded, and when the thermostat uses another pattern

They have no hot water program.

## Entities

| Entity | Program |
| --- | --- |
| `thermostat/hc<n>/switchtime` | the program in use on that heating circuit (`program` 1 or 2) |
| `thermostat/dhw/switchtime` | hot water |
| `thermostat/dhw/circswitchtime` | circulation pump |

The value shows one day, for example `mo 06:00 comfort, 18:00 eco`. It follows today once the clock is set (Monday until then).

| Write | Effect |
| --- | --- |
| `mo` … `su`, or `0` … `6` | show that day |
| `today` or `7` | follow today again |
| `<day> <0-5> <hh:mm> <mode>` | set switch point 0 to 5 of that day, e.g. `mo 1 18:00 eco` |
| `<day> <0-5> not_set` | clear that switch point |

Times are in 15-minute steps. On a heating circuit the mode is `off`, `eco`, `eco+`, `comfort` or `on` for a level program, or a temperature such as `21.0` (in 0.5 °C steps) for an absolute program (`switchprogmode`). Hot water and circulation use the modes their entity lists. Changing a point doesn't change the day shown. `today` can't be used to write a point.

```bash
curl -X POST -H "Authorization: Bearer emsesp_..." -H "Content-Type: application/json" \
  -d '{"value":"mo 1 18:00 eco"}' http://ems-esp.local/api/thermostat/hc1/switchtime
```

Writes need a "Read and Write" API key or an admin, and follow read-only mode and the write limits like any other value.

## The whole week: `GET /rest/switchProgram`

The Web UI reads all 7 days at once from `GET /rest/switchProgram?hc=1`. `hc` is 1 to 8; without it the first heating circuit with a program is used. Add `program=1` or `program=2` for program A or B instead of the one in use, or use `target=dhw` (hot water) or `target=circ` (circulation pump) instead of `hc`. It only reads what EMS-ESP already received from the thermostat, sends nothing on the bus, and doesn't change the day the `switchtime` entity shows. It needs a Web UI sign-in, as API keys only work on `/api`. With an API key use the `switchprogram` command below, it gives the same JSON.

```json
{
  "hc": 1,
  "tag": "hc1",
  "rc300": true,
  "absolute": false,
  "times_only": false,
  "program": 1,
  "active": 1,
  "programs": 2,
  "loaded": 7,
  "complete": true,
  "days": [
    {
      "day": "mo",
      "points": [
        { "no": 0, "time": "06:00", "minutes": 360, "mode": "comfort" },
        { "no": 1, "time": "18:00", "minutes": 1080, "mode": "eco" }
      ],
      "empty": false
    },
    { "day": "tu", "points": [], "empty": true }
  ]
}
```

| Field | Meaning |
| --- | --- |
| `hc`, `tag` | the heating circuit |
| `rc300` | `true` for the RC300 family, `false` for the RC100 model; the Web UI uses it instead of guessing from the thermostat name |
| `times_only` | `true` for an RC100 model whose week has loaded: only the times can be changed, not the modes |
| `absolute` | the program uses temperatures (`mode` is e.g. `21.0`) instead of levels |
| `program`, `active` | the program in `days`, and the one the thermostat follows: `1` = A, `2` = B |
| `programs` | `1` when the thermostat has no other program. It takes about 10 minutes after a restart to find out, until then it's `2`. Heating circuits only |
| `loaded`, `complete` | how many days have arrived from the thermostat, and whether that's all 7 |
| `days[].day` | `mo` … `su` |
| `days[].points[].no` | the switch point number 0 to 5, to use in a write. Unused points are left out, so numbers can have gaps |
| `days[].points[].minutes` | time of day in minutes, the same as `time` |
| `days[].empty` | no switch points, or the day wasn't received from the thermostat yet |

For hot water and the circulation pump the answer has the same `days`, `loaded` and `complete`, but no `hc`, `programs` or `times_only`. `tag` is `dhw` or `circ`, `program` and `active` are always `1`, and there are two more fields:

| Field | Meaning |
| --- | --- |
| `own` | `true` when the operating mode makes the thermostat follow this program |
| `mode` | the operating mode as the thermostat's own number; left out until it's known |

Without a thermostat that has a program, or for a heating circuit without one, the answer is `{"hc":0,"rc300":false,"days":[]}`.

## The whole week with an API key: `switchprogram`

| Command | Program |
| --- | --- |
| `GET /api/thermostat/hc<n>/switchprogram` | the heating circuit's program in use. Send the value `1` or `2` for program A or B |
| `GET /api/thermostat/dhw/switchprogram` | hot water |
| `GET /api/thermostat/dhw/circswitchprogram` | circulation pump |

For program B, send `{"value":"2"}` as the request body. `?value=2` in the URL is ignored on these paths and the program in use comes back; only the old `/api?device=…&cmd=…&value=…` form reads URL parameters. Without a hot water or circulation program the command fails with `no hot water program` or `no circulation program`.

The answer is the same JSON as from `/rest/switchProgram`. Any API key may read it, also a read-only one, and like `/rest/switchProgram` it sends nothing on the bus. The heating circuit command exists for the RC300 family and the RC100 model, the hot water and circulation commands only for the RC300 family.

```bash
curl -H "Authorization: Bearer emsesp_..." http://ems-esp.local/api/thermostat/hc1/switchprogram
```

Over MQTT, publish an empty message (or `1` or `2` for program A or B) to `ems-esp/thermostat/hc1/switchprogram`, without the retain flag. For hot water use `ems-esp/thermostat/dhw/switchprogram`. The answer comes on `ems-esp/response`, for which "Publish command output to a `response` topic" must be on in the MQTT settings (off by default). A JSON message such as `{"cmd":"hc1/switchprogram","value":""}` to `ems-esp/thermostat` works too, but it needs the `value`.
