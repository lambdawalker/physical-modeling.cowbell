# Reference bells in Foundry 3.2

[Play the 40-second demo](https://lambdawalker.github.io/physical-modeling.cowbell/Reference-bells.wav). Every two seconds you hear a new shell. The first strike hits the open mouth and the second taps the open body. Foundry synthesizes both at MIDI velocity 110 with variation off. The demo applies one gain adjustment across the entire file and fades the final 30 ms of each note.

In Foundry, select Bell 1 and click the name above the render. Choose a profile marked **NEW**. Use **Q** and **E** to play the pair, then try **W** for a damped tap. If you previously imported a measured fit, switch to factory modes. Reset Shell to clear any material and dimension overrides.

| Time | Profile | Time | Profile |
| --- | --- | --- | --- |
| 0:00 | LP ES-13 Claro | 0:20 | La Rosa 4″ |
| 0:02 | Pearl PCB6 | 0:22 | La Rosa 5″ |
| 0:04 | LP206AVH | 0:24 | La Rosa 7″ |
| 0:06 | Stagg TC-4 | 0:26 | LP ES-12 Cha-Cha |
| 0:08 | CMS 5″ | 0:28 | LP ES-3 Bongo |
| 0:10 | CMS 6″ | 0:30 | LP ES-8 Songo |
| 0:12 | CMS 7″ | 0:32 | LP ES-14 Mambo |
| 0:14 | Herch 5″ | 0:34 | LP ES-10 Bongo |
| 0:16 | Herch 7″ | 0:36 | LP ES-11 Claro |
| 0:18 | Herch 9″ | 0:38 | LP ES-17 Big Band |

## What the recordings contributed

Each new shell has 16 resonances. Spectra from different stages of the strike helped identify recurring peaks and estimate how quickly each one fades. The mouth and body excite those resonances in different proportions. For example, the handheld ES-13 has strong open components near 1,082 and 1,689 Hz. The body brings out 1,825 and 1,904 Hz. The tuning control displays a reference mode, which can be quieter than the strongest audible peak.

The engine models the quick drop after contact separately from the slower ring. Extra damping relaxes over roughly 24 ms at the default decay. A short burst of filtered noise approximates unresolved high frequencies at impact. Moving the stick changes how strongly it excites each mode. Grip, mount, shell material, angle and hardness still shape the result. The plug-in needs no source audio or analysis software.

The estimates include the effects of the player, room, microphone and compression. LP206AVH has a modeled body response inferred from its exposed mouth strikes. The Salsa Series clip offers only a few hits per model. The Ridge Rider drum mix obscured the bell, and the Black Cowbells clip lacked reliable model IDs. Neither informed a new profile. Existing profile numbers are unchanged. Check older DAW automation that stores the profile selector as a fraction of its range, since the selector now has 35 values.

## Comparing the sound

Across 40 additional strikes from the same 14 demo tracks, average spectral similarity rose from **0.532** to **0.856**. Median absolute error in the strongest peak fell from **49.5 Hz** to **1 Hz**. Each baseline takes the best score among the original 15 profiles for that strike and metric. Each new score uses the named profile. Both play the same articulation. The spectral comparison uses the first 158 ms and doesn't evaluate the entire tail, the feel of playing, or listener preference. The numbers describe these recordings only.

The check uses cosine similarity across four Hann-windowed magnitude spectra at 0–20, 18–65, 60–110 and 110–158 ms. Bins are 10 Hz wide below 9 kHz, smoothed with an 18 Hz Gaussian standard deviation. A separate peak search uses the first 5,200 samples at 48 kHz from 270 Hz up to 9 kHz. It has a 1 Hz FFT grid. Echoes and nearly equal peaks can change which mode wins.

Run the following from the project root on Linux with a C++20 compiler and Python with NumPy. The optional comparison requires SciPy, PyAV and the matching local audio tracks. The [comparison script](../Source/tools/reference-check.py) lists the video IDs and strike offsets. It reads files by ID and makes no downloads.

```sh
python3 Source/tools/reference-check.py --demo /tmp/reference-bells.wav
python3 Source/tools/reference-check.py --audio ~/dev/cowbell-videos/audio
```

## Dimensions

The new profiles use estimated wall thickness and opening dimensions. Nominal lengths come from clip labels and product listings. LP lists the [ES-13](https://www.lpmusic.com/products/es-13-salsa-claro-7-1-4-handheld-cowbell/) and [ES-11](https://www.lpmusic.com/products/es-11-salsa-7-1-4-claro-cowbell/) at 7¼ inches and the [ES-12](https://www.lpmusic.com/products/es-12-salsa-5-cha-cha-cowbell/) at 5 inches. The [ES-3](https://www.lpmusic.com/products/es-3-salsa-8-handheld-bongo-cowbell/), [ES-8](https://www.lpmusic.com/products/es-8-salsa-8-songo-cowbell/), [ES-10](https://www.lpmusic.com/products/es-10-sergio-george-salsa-8-bongo-cowbell/), [ES-14](https://www.lpmusic.com/products/es-14-salsa-8-skinny-mambo-cowbell/) and [LP206AVH](https://www.lpmusic.com/products/lp206avh-alex-van-halen-signature-cowbell/) use 8 inches. See also the [LP catalog for ES-17](https://a.storyblok.com/f/165398/x/f657eae4c6/lp_cowbell_catalog_2017.pdf#page=12) and [Pearl Primero 6-inch listing](https://www.steveweissmusic.com/products/pearl-primero-6-cowbell).
