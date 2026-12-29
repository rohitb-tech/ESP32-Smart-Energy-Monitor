# Bench validation record

Record board revision, firmware commit, reference meter, resistor tolerance and supply settings. All physical checks below are pending.

| Test | Expected result | Observation |
|---|---|---|
| USB only, load supply off | No sustained positive power | Pending |
| 5 V with 150 Ω load | About 0.167 W, subject to tolerance | Pending |
| Ten minutes at constant 0.167 W | Energy increases by about 0.0278 Wh | Pending |
| Set alert to 0.10 W under load | Dashboard warning | Pending |
| Change price to ₹10/kWh | 1 Wh would cost ₹0.01 | Pending |
| Export a minute of history | CSV has source, time and measurement columns | Pending |
| Disconnect phone from AP | Offline indication after request timeout | Pending |
| Boot without sensor, wiring changed with power off | API returns 503 | Pending |

For each nonzero reference measurement compute 100 × (reading − reference) / reference. Investigate polarity, contact resistance and shunt value before adjusting calibration. At zero use absolute error. Never place a meter set to current across the supply.
