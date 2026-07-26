# RubyFPV 11.9.2 — Development Roadmap

Status as of 2026-07-26. This branch (`local/11.9.2-dev`) is our development
line: `wkumik/RubyFPV` v11.9.1 + our accumulated fixes. See `CLAUDE.md` for
build/release process and `MASTER_PLAN.md` for the original waybeam_venc
integration history (superseded — see below).

## What's already done (verified in source, not yet live-tested)

These were assumed to need work but turned out to already be complete in the
v11.9.1 base or in our own earlier commits. Re-verify live before building
further on top of them.

- **Bandwidth 5/10/20/40MHz** — full UI selection, GS + vehicle radio
  reconfiguration, datarate calculation for narrow widths. Commits
  `e9e56e2`..`0e9504a`.
- **Persistence bug (just fixed)** — `validateRadioSettings()` was wiping
  HT40/10MHz/5MHz flags right before save whenever the quick "change
  bandwidth" path (`test_link_params.cpp`) ran, because it never set the
  `MODEL_RADIOLINKS_FLAGS_HAS_NEGOCIATED_LINKS` /
  `MODEL_RUNTIME_RADIO_CAPAB_FLAG_COMPUTED` flags that the full negotiation
  wizard sets before calling the same validator. Fixed on both vehicle and
  station side (`88693a6`). **This is the highest-priority thing to verify
  live** — flash `ruby_image_radxa3ew_11.9.2_persist-fix.img` +
  `rubyfpv-ssc338q-11902-nor-persist-fix.tgz` and confirm a bandwidth change
  actually sticks across a GS or VTX reboot.
- **Boot default 20/20MHz** — `S99wifi-fix` no longer hardcodes 10MHz.
- **waybeam_venc encoder backend** — turns out to already be merged into
  `wkumik/RubyFPV` main (commit `6ef9f18`, ancestor of `v11.9.1`), superseding
  the separate `waybeam-integration-phase1` branch we almost cherry-picked
  from (older/simpler version, would have been a regression). Full runtime
  backend selector (`hardware_cam_backend.cpp`), majestic/waybeam field-name
  translation, onboard SD recording via waybeam's own HTTP API.
- **Waybeam audio path** — `.audio.sampleRate` (waybeam) vs `.audio.srate`
  (majestic) key mapping, PCM codec, volume, and — critically —
  `ruby_rx_commands.cpp`'s `COMMAND_ID_ONBOARD_RECORD` handler already
  ensures audio is enabled before recording starts, with a polling
  status-check to avoid false failures on the first recording after boot.
  User-facing gap: `has_audio_device` is a manual toggle in
  `menu_vehicle_audio.cpp`, not auto-detected — someone has to turn it on
  once per vehicle. Fine as-is (RubyFPV supports many camera modules without
  a mic), just needs to be in the setup checklist.
- **Bluetooth audio output (GS → headset/speaker)** — also already fully
  wired: `menu_controller_audio_bt.cpp` scans/pairs/stores the MAC,
  `processor_rx_audio.cpp` routes the RF-received audio through
  `aplay -D bluealsa:DEV=<mac>,PROFILE=a2dp`. Depends on `bluealsa` running
  as a system service on the GS (deployment prerequisite, not code).
- **Narrowband WiFi driver (rtl88x2eu)** — `CONFIG_NARROWBAND_SUPPORTING`
  enabled in the correct `CONFIG_RTL8822E` block. Must be built natively on
  the GS against its own kernel headers (documented in `CLAUDE.md` §6b) —
  couldn't build/deploy the `.ko` itself without live device access this
  session.

## Not yet done — real remaining work

### 1. Live validation pass (blocking everything else)
Nothing above has been confirmed on real hardware this session (VTX SSH was
down throughout). Before any new feature work:
- [ ] Flash NOR + GS image, confirm boot comes up at 20MHz/20MHz on both ends
- [ ] Change bandwidth from the GS UI, confirm it applies immediately AND
      survives a reboot on both sides
- [ ] Enable onboard SD recording with audio, confirm the SD file actually
      has a non-silent audio track (waybeam audio path — untested)
- [ ] Pair a Bluetooth headset, confirm RF-received audio is actually
      audible through it, measure any added latency
- [ ] Build+load the patched rtl88x2eu.ko on the GS, confirm `iw ... set
      freq X 5MHz` / `10MHz` no longer errors

### 2. Waybeam Phase 2 — unix socket transport (latency win)
Per the (superseded but still valid on this point) MASTER_PLAN: switch
`outgoing.server` from `udp://127.0.0.1:5600` to `unix://ruby_video`
(abstract namespace). Saves a localhost UDP round-trip through the kernel
network stack on every frame. This is the most concrete, well-scoped
latency improvement identified so far — worth doing before anything RF-side.
Needs: AF_UNIX SOCK_DGRAM recv path in `video_source_majestic.cpp` behind a
transport abstraction (keep UDP as fallback for majestic, which may not
support unix sockets).

### 3. Waybeam Phase 3 — expose more encoder features in the UI
- `/request/idr` already wired into the missing-packets recovery branch
  (worth confirming it's actually triggering correctly under real packet
  loss, not just present in code)
- ROI QP gradient (`fpv.roi*`) — center-priority encoding, could reduce
  perceived latency/quality tradeoff without more bitrate
- Sensor FPS unlock (IMX415/335 to 120fps) — currently capped by the UI's
  FPS menu regardless of what the sensor actually supports
- Gyro EIS toggle (Star6E only)
- Live resolution change without a full pipeline restart (waybeam supports
  in-process reinit; majestic doesn't)

### 4. RF-level latency reduction — needs its own investigation pass
Not scoped yet. Candidate angles, roughly in order of expected effort vs
payoff, to investigate before committing to any of them:
- **Retransmission/FEC tuning at narrow bandwidths** — 5/10MHz links have
  much less raw throughput; current FEC ratios were tuned for 20/40MHz.
  Worth checking `adaptive_video.cpp`'s bitrate/FEC curves specifically
  account for the new narrow widths rather than just clamping bitrate.
- **Radio link test/negotiation cycle time** — every bandwidth or frequency
  change currently goes through a multi-second test-and-verify cycle
  (`test_link_params.cpp` state machine). Whether this can be shortened for
  same-link-just-different-width changes (vs. a fresh frequency) is worth
  a look, since it directly affects how "instant" a bandwidth switch feels.
- **Video capture → encode → RF TX pipeline hops** — the unix-socket item
  above (#2) is the first concrete step here; whether there are other
  avoidable IPC hops between camera capture and radio TX on the vehicle
  side needs profiling on real hardware, not guesswork.
- **802.11 frame aggregation / MCS rate selection** — whether the current
  MCS/legacy datarate selection logic picks the actual lowest-latency
  option for a given link quality, or just the highest-throughput one,
  needs checking — those aren't always the same choice.

This whole section needs real RF captures / timestamped round-trip
measurements on hardware before picking specific changes — no code changes
should land here speculatively.

## Sequencing recommendation

1. Live-validate what's already built (section "1" above) — everything
   downstream depends on knowing the baseline actually works.
2. Unix-socket transport (#2) — small, well-scoped, clear latency win,
   doesn't require new hardware measurement to justify.
3. RF latency investigation (#4) — do the measurement pass *before* writing
   any code, since every candidate above needs data to know if it's worth
   the risk of touching the radio stack.
4. Waybeam Phase 3 UI exposure (#3) — feature work, lowest urgency, do once
   1-3 are solid.
