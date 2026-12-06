# Releases

## Noeulim 1.1 — `FM-1_4010100`

- **The scenes repainted:** all six in ink with light colour washes, drawn in layers (sky, far, middle, near, accents)
  so water, mist and snow pass in front of or behind the land; each mood has its own colours, its own time of day
  and its own moving figure (a sailing boat, a branch of berries, a lantern boat, a scholar on his donkey, cranes,
  maple leaves), and a mood change crossfades over a few seconds.
- **Nine new instruments** (45 in all, chosen with the knobs; program change still picks 0 to 33): FM Dam Jong and
  Ink, Noise Foam, Drift and Drip, Formant Piri, Analog Under, String Mute and Modal Tube.
- **External MIDI clock:** the tempo follows the clock even without Start, also in scenes whose BPM is Off; the top
  line shows the measured BPM next to EXT, and the delay follows it. Pulses are timed as they arrive, so the
  tempo holds steady. With clocks on both USB and TRS, the port that sent Start leads.
- **USB name "NOEULIM FM-1"**, so FM-1 tools that look for "FM-1" in the port name find the unit
  ([issue #1](https://github.com/Uendeligh/noeulim-fm1-source/issues/1)).
- **Saving:** while playing, a save that would pause the sound waits (the top line says "Not saved yet") and is
  made when playback stops; an unchanged setting is not saved again.
- **Within a scene the key and scale stay the same** when the mood changes (each scene has its own scale; the Key
  page still overrides it). In track mode, a track set to Scene shows the scene's instrument in brackets.
- **Fixes:** CC 120 and 123 now silence only the MIDI notes on that port and channel (the scene's drones go on);
  the delay's upsampler, non-FM pads struck again, the two-second hold across a scene change, the string engine's
  tuning, and other sound and timing fixes from three code reviews.

## Noeulim 1.0 — `FM-1_4010000`

- The first Noeulim release: six ink-wash scenes (Sunset, Snow, Aurora, Rain, Willow, Grove) whose movement is the
  music, five tracks and a mixer, effects, global MIDI menus and 36 instruments across seven engines.
  The user's guide is [사용설명서.md](사용설명서.md); the source of each part is in [LICENSING.md](../LICENSING.md).
- Noeulim identities are `FM-1_4` + major, minor and patch as two digits each.

## ZEN-1 releases (the base of Noeulim)

Identities are `FM-1_6` + major, minor and patch as two digits each; the FM-1 reports the identity
(`python3 tools/fm1_install.py --info`). FuMi-1's own releases, up to 1.0.3 where ZEN-1 began, are in
[its changelog](https://github.com/cartesive/fumi-1/blob/main/docs/CHANGELOG.md).

## 1.2 — `FM-1_6010200`

- **The panel's lights (ENV):** On, Auto or Off, kept across power-offs. Auto puts every light out after 30 seconds
  with nothing touched and brings them back at a touch; Off keeps the panel dark, for a dark room (everything still
  works). The status card (tap HOME) shows the setting. The koto keeps its own lights. Thanks to ghostly606-gmcg for asking.
- **A Key page** (FX's fifth): Key (the mood's, or C to B), Scale (the mood's, or Yo, In or Min'yo), Chord (Moving,
  or Held on the home chord) and Drift (Off, Slow or Often), one setting for every mood and scene, to play along in
  your key. The drone and the notes glide to a new key or scale. Thanks to anubispop for asking.
- **The koto's big instrument names** take half the flash (4 shades instead of 16; the same to the eye).

## 1.1 — `FM-1_6010100`

- **Sakura:** the clouds drift smoothly, a pixel at a time (slow ones had flickered back and forth as they went);
  the water right beside the tree's trunk no longer shows still specks of pale blue; the sun's glitter on the water
  is gone (it read as static).
- **Sakura at night:** the moon is Hotaru's (it had been a plain white disc): its face from a real map, a new phase and
  size each picture, a soft glow; it rises over the hills at the hour its phase really does, crosses behind the tree
  and the clouds and sets toward dawn. In the Night mood it stands clear of the tree, on the right.
- **A new moon each night (Natural):** Sakura and Hotaru take another phase each time the cycle comes round, so a
  long listen sees the moon change, but never in sight: Sakura's changes at noon; Hotaru's moon pales into the dawn
  twilight and the next night's comes out of the dusk.
- **Koi:** the frogs drawn anew: no dark outline (they read as black lines on the pads), shaded in their own
  colors with a wet shine and a small shadow, their legs folded at their sides, raised eyes. They face the way they
  jump, leap with their legs stretched out and their shadow on the water below, make the pad bob as they land and
  splash as they dive in, and blink, breathe and turn a little while they sit. They always come up out of open water and
  dive back into it, never onto or off the stones at the edge.
- **Koi at night:** the lantern's glow on the moss and its light on the water drawn anew (a smooth warm wash, and
  shimmering streaks on the ripples, in place of dotted patterns), a flame in its firebox; and a second lantern, a
  low snow-viewing lantern (yukimi-dōrō), at the top right. Each lantern's light breathes slowly on its own, never in
  step with the other.
- **Hotaru:** the clouds drawn anew: soft wisps in the sky's own colors (no cross-hatching), with uneven edges,
  silvered near the moon, veiling it smoothly as they cross. The mist drawn anew the same way: smooth fog (no
  cross-hatching) in drifting wisps that thicken and part, a little brighter under the moon, rising and thinning toward
  dawn; the reeds stand in front of it, a firefly's light spreads softly in it, and the farmhouse window glows warm
  through it.

## 1.0.2 — `FM-1_6010002`

- **Sakura:** the water behind the tree's trunk moves like the rest of the river (its reflection had stayed still),
  and the light's streaks and the rain's rings come anywhere on the river.

## 1.0.1 — `FM-1_6010001`

- **Sakura:** the far bank's reflection now reaches across the whole river, behind the tree's trunk too. The trunk
  had hidden the water to its left and cut a wedge out of the reflection to its right.

## 1.0 — `FM-1_6010000`

The first public release.

- **Three scenes:** Sakura (a cherry tree over a narrow stream), Koi (a garden koi pond) and Hotaru (fireflies over a
  stream under a real moon), each in painterly or pixel-art style, with a new picture at the press of PLAY.
- **Moods:** Natural (a day or a night in half an hour) and four of each scene's own, each with its own key and
  scale; changing mood glides over about thirty seconds. Every mood remembers your tweaks across power-offs and can
  be reset to how it was made.
- **The music:** notes from what happens on screen, a breathing drone, the slow tide, rests, phrases from loops of
  unequal length, echoes, Space and Warmth; Japanese pentatonic scales chosen so every key sounds right (Yo by day,
  Min'yo from golden hour, In only for Hotaru's Deep Night); sixteen white keys, sixteen notes, playing along.
- **Nature:** CC0 recordings (brook, breeze, crickets, frogs, owl, bush warbler, a bamboo knock) with synthesized
  wind and water; showers and mist that come and go. Rain sounds as rain on water does: mostly soft ticks, a few small
  ringing plips, the drops you see land heard where they land, heavier and lighter by turns, and after a shower a
  minute of drips thinning out.
- **Sakura:** a Somei-Yoshino cherry, pale sprays of flowers lit from above (and from below at night), over a narrow
  stream; its far bank a stone wall planted a new way each picture (now and then a full promenade, mostly groups,
  sometimes a few alone): cherries near-white, pink and yamazakura, now and then a weeping cherry, willows and
  evergreens, paper lanterns; rounded spring hills behind, sometimes snow-capped; all mirrored in the water, with
  ripples, wakes, petal rafts and the sun's glitter; our bank with roots, stones, reeds, rapeseed and violets.
- **Koi** of the real varieties, patterned and shaded, gliding, hovering, following and rising to feed, coming over
  when you play; a garden pond of a new shape each picture: mossy stones, iris, ferns, a maple, lily pads, a bamboo
  shishi-odoshi and its stone basin, a stone lantern; a moonlit night.
- **Hotaru:** Genji fireflies flashing every four or five seconds, slowly falling into one shared pulse; a few at
  dusk, the rest coming out over a few minutes, the most early in the night and fewer toward dawn; far ones along the
  far bank, before woods of broadleaf crowns and a stand or two of cedars. Its moods follow the night: Dusk, Festival (early, a full moon rising), Quiet Night, Deep Night.
- **The panel:** four pages of knobs in every scene (Scene, Volume, Nature, Music; FX forward, SEL back), calm lights
  only where a button does something, every white key softly lit, a status card on HOME, saves that never interrupt
  the sound or flicker the key lights; a welcome card the first time it starts.
- **A sleep timer** (SEQ: 15 minutes to 8 hours): the picture dims over the last ten minutes, then everything fades
  out to dark and quiet until a button or key wakes it.
- **FuMi-1's koto instrument** as a mode (hold HOME), with FuMi-1 1.0.7's instruments (koto, sho, shakuhachi, flutes,
  kokyū, taiko, hyōshigi, mokugyo, harp); MIDI in plays at its velocity.
- **The installer** (Chrome or Edge, or `tools/fm1_install.py`) installs ZEN-1 and can put the stock firmware back;
  the installer page, the emulator and the site work with a keyboard and a screen reader. The host simulator and the
  browser emulator run the same code as the FM-1.
