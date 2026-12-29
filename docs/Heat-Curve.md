# Heat Curve card: testers wanted

The 3.10.0 dev builds have a new **Heat Curve** card. It draws a heating circuit's heat curve, meaning the flow temperature the circuit runs at for each outdoor temperature. It is worked out from the thermostat's settings, and a dot shows the flow temperature the thermostat is asking for right now. The card only reads values; settings are still changed on the circuit's page.

The thermostat doesn't send its curve over the EMS bus, so EMS-ESP rebuilds it from the settings. For one mode that is exact, but for the most common mode it is an estimate. We need people to compare the card with what their thermostat really does.

## Where to find it

- On the **Dashboard**, one `Heat Curve` card with the circuit name below the title, and a switch when several heating circuits have a curve. Like the other cards it can be moved or hidden in Edit Layout.
- In the **Dashboard menu**, on the heating circuit's own page, below the time program.

The card only appears when the thermostat sends everything the curve needs (see [Supported thermostats](#supported-thermostats)).

## What the card shows

- **The curve**: flow temperature (vertical axis) against outdoor temperature (horizontal axis) from −20 to +20 °C. It stops at the summer cut-off, which is drawn as a vertical line, and at the room setpoint, because a circuit doesn't heat above that.
- **The dot**: the flow temperature the thermostat asks for now (`targetflowtemp`), placed at the current outdoor temperature. The same values appear as text below the chart. Point at the chart, or slide a finger along it, to read the curve at another outdoor temperature.
- **Today's outdoor range**: a shaded band from today's lowest to highest outdoor temperature. It comes from the energy history, which takes a reading every 10 minutes, and is stretched to include the live value. It isn't shown on 4 MB boards, or before the temperature has changed today.
- **The line style**: a solid line when the curve is exact (outside basepoint mode), and a line marked as an estimate in weather-compensated mode.
- **A warning** when the dot is more than 3 K above or below the curve, with room influence already allowed for. Typical causes are room influence the thermostat doesn't report, an active boost, or a temporary change. If you see it often while nothing special is going on, the estimate is probably wrong for your system, and that is exactly what we want to hear about.

All temperatures follow the gateway's °C/°F setting.

## How it is calculated

### Values used

All values come from the thermostat that owns the circuit's design temperature (a remote control on the same circuit is ignored):

| Value | Entity | Used for |
| --- | --- | --- |
| Design temperature | `hc/designtemp` | flow at the design (coldest) outdoor temperature |
| Minimal external temperature | `minexttemp` | the design outdoor temperature |
| Base point | `hc/baseflowtemp` | flow at +20 °C outdoor (outside basepoint mode only) |
| Control mode | `hc/controlmode` | straight line or bent curve, or no curve at all |
| Heating type | `hc/heatingtype` | how much the curve bends (floor or radiator/convector) |
| Room setpoint | `hc/seltemp` | moves the curve up or down (21 °C if missing or outside 5–30 °C) |
| Offset | `hc/offsettemp` | moves the whole curve up or down |
| Comfort point and offset | `hc/comftemp`, `hc/comfoffset` | extra flow around and below the comfort outdoor temperature (outside basepoint mode only) |
| Min/max flow | `hc/minflowtemp`, `hc/maxflowtemp` | limits the result |
| Summer cut-off | `hc/summertemp` or `summertemp` | heating stops above this outdoor temperature |
| Target flow | `hc/targetflowtemp` | the dot |
| Room influence | `hc/curroominfl` | allowed for before the 3 K warning |
| Outdoor temperature | `dampedoutdoortemp`, else boiler `outdoortemp`, else heat pump `hptl2` | the dot's position; the damped value is what the thermostat itself works with |

### Formulas

All temperatures are in °C (°F values are converted first):

- *T* is the outdoor temperature
- *room* is the room setpoint
- *design* is the design flow temperature
- *minExt* is the minimal external temperature

The curve is defined for a room setpoint of 21 °C.

**Outside basepoint mode (RC300/RC310), exact.** This is a straight line from the base point at +20 °C outdoor to the design point at *minExt*:

```
flow = base + (design − base) × (20 − T) / (20 − minExt) + 2 × (room − 21) + offset
```

A room setpoint 1 K lower moves the whole line down by 2 K.

**Weather-compensated mode (RC300 family) and outdoor mode (RC30/RC35), estimated.** The curve is bent with a radiator exponent *n*: 1.1 for floor heating and 1.15 for radiators and convectors:

```
flow = room + (design − 21) × ((room − T) / (21 − minExt)) ^ (1 / n) + offset
```

A room setpoint 1 K lower moves this curve down by about 1.6 K. Buderus doesn't document the thermostat's real formula. The room setpoint of 21 °C and the shape of the curve were matched to readings from a BC400 ([#3596](https://github.com/emsesp/EMS-ESP32/issues/3596)), so other thermostats still need testing.

**Comfort point (outside basepoint mode only).** This applies when the comfort offset is above 0. The *peak* is the flow of the line at the comfort point plus the comfort offset:

- From 5 K above the comfort point down to the comfort point, the flow rises in a straight line from the normal line to the peak.
- Below the comfort point the flow stays at the peak until the normal line is higher, then follows the normal line.
- If the normal line is already at or above the peak 5 K below the comfort point, the flow goes in a straight line from the peak to the normal line over those 5 K.

This was matched to readings from a BC400 and an RT800. In weather-compensated mode the BC400 ignores the comfort point, so the card does too.

**For both modes, afterwards:**

1. The result is limited to the min and max flow temperature (when those are set).
2. No flow is drawn where the outdoor temperature reaches the room setpoint or is above the summer cut-off.

## Supported thermostats

| Thermostat | Curve |
| --- | --- |
| RC300 / RC310 family (incl. BC400, HMC310 etc.), control mode *outside basepoint* | exact (straight line) |
| RC300 / RC310 family, control mode *weather compensated* | estimate |
| RC30 / RC35, control mode *outdoor* | estimate |
| any of the above in room, power or constant mode, or with heating type *off* | no card |
| RC20 / RC25 (no design point), Junkers FW/FR, CR120 / RC100 (other control modes) | no card |

## How to help test

1. Install the latest 3.10.0 dev build and open the Dashboard.
2. Check whether a Heat Curve card appears for each of your heating circuits, and say whether that's what you expected.
3. Compare the curve with your thermostat. Many Buderus/Bosch controllers show the heat curve or a table of flow temperatures in their installer menu, and a manual can help too. Please post:
   - your thermostat model and firmware;
   - control mode and heating type;
   - design temperature, minimal external temperature, base point (if any), offset, comfort point/offset, min/max flow and summer cut-off;
   - a few pairs of *outdoor temperature → flow temperature* read from the thermostat, and what the card shows for the same outdoor temperatures;
   - a screenshot of the card.
4. Watch the dot for a day or two. Without room influence or boost it should sit on or very near the line. If you often see the 3 K warning, post a screenshot together with `hc/targetflowtemp`, `hc/curroominfl` and the outdoor temperature at that moment.
5. Report anything that looks wrong: a card that appears for an unsupported thermostat or a circuit in room mode, a missing card, wrong units in °F, a curve cut off at the wrong place, or an outdoor range band that doesn't match the day.

Results from weather-compensated mode (RC300 family) and RC30/RC35 are the most valuable, because those curves are estimated. With enough data the exponent, and possibly the formula, can be tuned to match the thermostats.
