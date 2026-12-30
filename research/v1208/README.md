# Compact source map for dense lookup (V1208)
Dense resident page IDs do not need an open-address hash bank in ROM.
Generate the exact same ordered archive descriptors and source offset
rows, omitting the redundant hash arrays (90,624 bytes expanded;
50,464 bytes baseline). Host test against the actual original maps and
actual decoder load/unbind/bind event sequence passed both routes:
baseline149 maps/2,182 offsets, 6 binds/24 peak pages/69,397 hit visits;
expanded150 maps/4,164 offsets,7 binds/28 peak pages/136,323 hit visits.
Zero pool refusal or map mismatch. V1202 and V1207 produce these compact
headers from the owner-local sparse maps before actual ARM builds.
No source asset content or generated private metadata is distributed.
