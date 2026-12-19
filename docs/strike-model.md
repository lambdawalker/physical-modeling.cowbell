# One bell, three playable areas

[Playing by position](../README.md#playing-by-position) · [Nine strikes](../Demos/Surface-XY.wav) · [Matching MIDI](../Demos/Surface-XY.mid) · [Reference profiles](reference-bells.md)

Try playing the same note twice at the same velocity. Aim the first hit at the center of the broad wall and the second at the rolled lip. The stick touches a different part of the shell, so the mix of vibrations changes. Both hits feed the same bell. You can still close your hand on the sound left by the first hit.

## The strike and the resting hand

The execution point chooses where the next blow lands on the three working areas. The [Bodies pad](../README.md#modeling-and-capture) sets an independent resting contact on one bell. Raise its Pressure while the bell sounds and move it without striking again. Listen to the changing tail. Return Pressure to zero and keep the grip fixed before testing the surface.

## Follow a strike around the shell

Choose **Original** on Bell 1, switch off variation, set velocity to 105 and keep Y at 95. Use the area buttons beside the keyboard to turn the bell toward you. Type each X value and click **Strike**. Leave time for the bell to settle between comparisons.

| Area | X values in playing order | What to check |
| --- | --- | --- |
| Front | 64 → 0 | Move from the middle of the broad flat wall to its left boundary. |
| Bend | 127 → 96 → 64 → 32 → 0 | Start at the same boundary and follow the entire curve toward the side. |
| Side | 127 → 64 | Start where the curve ends and move into the narrow flat wall. |

Each area gets 128 X values. That gives the narrow bend as much control resolution as the broad front. X increases to the right in each focused view. Crossing from Front to Side takes you in the opposite direction. The jump from X 0 to X 127 at each join keeps the stick on the same point.

![A teal strip follows the bend under the crosshair. The amber circle marks the previous hit.](../Screenshots/ES15.png)

Now keep X at 64 and repeat on each area at Y 8, then Y 95. Y runs from the mouth at 0 toward the crown at 127. The rolled lip continues through the bend. Stick diameter, angle, edge radius and shell length determine how far up the wall the stick can still catch it. Set **Edge proximity** to zero to isolate the wall response. The clamp, back, interior and stand are outside the playing surface.

## What a note captures

For a MIDI example, use the factory note map with no learned overrides. Send the following on **channel 10**. Each row is a separate hit. Send its controllers before the note.

| Hit | CC104 area | CC102 X | CC103 Y | Note | Velocity |
| --- | --- | --- | --- | --- | --- |
| Front at the join | 0 | 0 | 95 | 60 | 105 |
| Bend at the same join | 64 | 127 | 95 | 60 | 105 |
| Center of the bend | 64 | 64 | 95 | 60 | 105 |
| Bend near the lip | 64 | 64 | 8 | 60 | 105 |

The note picks Bell 1. Channel 10 remembers the aim. The point stays with the impact and its rebound. Changing X while the bell rings sets up the next hit. To damp the current ring, move grip with **CC1 on channel 1**, the channel for Bell 1. Mallet angle (CC21) and tangential velocity (CC105) also belong to that bell.

- **Independent positions.** Use separate note channels for simultaneous hits with different coordinates. Two notes on the same channel at the same instant share its aim. The editor keeps a separate target for each bell.
- **Open, muted and choke.** With XY active, the point supplies the placement for both mouth and body notes. Open and muted strikes still behave differently. Note 64 chokes Bell 1. Hand Bloom can change grip during the ring. CC26 cannot force a lip contact at the crown.
- **Classic playing.** Before any XY controller, the usual note and Classic position determine placement. Send CC121 on the note channel before the next note to clear its aim. CC20 also exits XY and sets Classic position on its addressed bell. The built-in phrases and step patterns use classic placement.
- **Recording.** In **More → System**, use **Record MIDI take** and **Stop and save take**. The file puts classic hits on channel 1 and positional hits on channels 2–14 for Bells 1–13. Each positional note has area, X and Y events ahead of it. Preserve the channels and controllers when importing. Use the same kit, grip and variation settings for comparison.

## Where the sound comes from

[The picker](../Source/Art.hpp) finds the visible triangle and resolves a bell, area and local coordinates. The [strike controls](../Source/StrikePanel.hpp) and [MIDI input](../Source/Surface.hpp) address the same surface. The preview shows the next target. The amber marker and stick use the performed contact, so changing the view or the next target cannot move an existing hit.

[The voice](../Source/Engine.hpp) blends the profile's mouth and body responses by height. The signed shape of each mode determines how much the stick excites it at that location. On the nine curved strips, the direction perpendicular to the shell turns through a quarter circle. The model combines the two neighboring responses and uses the exact flat-wall calculation at each join. The force from each impact adds to the 16 modes already ringing in that bell.

**What is estimated.** The profiles provide reference sounds at selected positions. The shapes between them and the stiffness of the bend are design estimates. Effective contact stiffness rises by up to 35% at the middle of the fold. This shortens the modeled contact by up to about 14% before duration limits. The bell keeps its tuning across the three areas.

## Implementation and checks

Foundry owns the surface boundaries, controller assignments, profile data and response of the fold. [Pulso Common at the pinned revision](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/3d436111a38d489223c40458fb58f217052f756d/docs/Engines.md) supplies typed events, position encoding, force projection, edge overlap and additive pulses. [MIDI export](../Source/Performance.hpp) uses Common's track writer. Motion and scraping models can reuse the event and MIDI code independently of the strike model.

Run [the Linux test script](../scripts/linux/README.md) with `./scripts/linux/test.sh`. The [surface tests](../Source/tests/surface-test.cpp) compare the two descriptions of each join at every MIDI height and check all nine strips. The [panel tests](../Source/tests/panel-test.cpp) check controller order in recorded takes. The [canvas tests](../Source/tests/canvas-test.cpp) exercise all three focused views at different display sizes.
