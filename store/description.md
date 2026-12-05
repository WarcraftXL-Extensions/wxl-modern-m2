# Modern M2

Creatures, characters, spell effects and doodads from newer versions of the game load and draw in your 3.3.5a client as
they were made. The extension reads the newer model files directly: nothing is converted, and your files stay as they
are.

- **Newer models load.** Models made for later clients load and animate, with their skeletons, their animations, their
  particles and their cameras. Large models and rigs with many bones draw whole, and the mouse still selects the model
  under it.
- **Far models are simpler.** A model seen from a distance is drawn from its simpler version, faded in and out as you
  approach, so busy places cost less to draw.
- **Retail characters.** Players and NPCs can be drawn with the retail character models of their race, with their
  customization, their faces, their skin and their retail equipment, on the selection and creation screens too.
- **Cloaks and pendants move.** Cloaks, belts, chains and other hanging pieces of newer models swing as the character
  runs, turns and jumps, and the wind of the zone blows them.
- **Effects look right.** Glows fade into the ground and walls instead of being cut, trails are smooth curves, particles
  of several textures, newer blend modes and flat spell effects on uneven ground are drawn as they were made. The
  extension's shaders are compiled the first time you start the game, which can take a moment, and kept for the next
  starts.
- **Smoother frames.** Models are animated on several cores, and with wxl-modern-scene installed, doodads hidden behind
  the terrain and buildings can be skipped. This is off by default.
- **Fewer crashes.** A model the client cannot test under the mouse, or a broken particle, is left out instead of ending
  the game.

## Works with

- wxl-db2 supplies the file names that newer files use, the retail character customization and the retail item tables.
  Without it, only files stored under their numbered names are found, and characters and items stay as the client draws
  them.
- wxl-modern-scene lets glows fade into the world, tells the extension where the fog starts, and adds the doodad
  occlusion.

## Requirements

WarcraftXL on a 3.3.5a client, build 12340. The shader compiler `d3dcompiler_47.dll` for the first start; if it is
missing, the client's own shaders draw the newer effects.

Every setting is in the `ModernM2` section and is described in the documentation.
