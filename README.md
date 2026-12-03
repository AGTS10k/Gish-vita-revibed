Gish Vita: ReVibed
====

Gish is a side-scrolling platformer video game with some physics puzzle elements developed by Cryptic Sea (pseudonym of Alex Austin), Edmund McMillen, Josiah Pisciotta and published by Chronic Logic in 2004. The game was featured in the first Humble Indie Bundle in May 2010. Following the success of the Humble Bundle promotion, Cryptic Sea pledged to go open source with the game which eventually happened under the GPLv2 on May 29, 2010. - [Wikipedia](https://en.wikipedia.org/wiki/Gish_(video_game)).

This is a fork of [isage's port of Gish to PS Vita](https://github.com/isage/Gish-vita), with the purpose of polishing it further into a more playable experience using AI. The details on what was done so far are mentioned in [Releases](https://github.com/AGTS10k/Gish-vita-revibed/releases) for each release.

The port uses SDL2, PVR_PSP2, OpenAL, and Ogg Vorbis libraries.

**_Full disclaimer_**: all changes made here **were done by AI** (Qwen3.8-27B and DeepSeek V4.1 Flash). While each change was directed and reviewed by me, I'm not able to code in C myself - I can only understand what the model did by looking at the code, and ask it when I don't. I tested the game after each change too, and fully beaten the campaign after major changes. If you encounter any bugs or other issues - please report them!

## Features
* The full original game is here: play the whole story campaign as well as custom campaigns and levels using game data from your legally owned PC version of the game, on your PS Vita!
* Controls adapted for the Vita - and you can customize them, too. All menus are accessible by both physical controls and touch - PS TV users aren't left out!
* Aspect ratio options: play in the original 4:3 or stretch to full screen, or try out the experimental expanded widescreen option!
* Graphics are same as on PC: every graphical feature from the PC version is here!
* Good performance: the game renders in smooth 60 FPS on levels where there aren't a lot of physics objects, and holds decent FPS in levels where there are decent amount of them. Certain objects (like colliding chains) are a bit too heavy for the Vita's CPU - so expect some slowdowns in certain levels! Full overclock is recommended.
* Fully reworked Options menu - control every aspect of the port from the game itself, no need to edit config files anymore!

Note: the game is based on the 2010 open-source release and does not contain certain features present in the later versions. This is a classic experience.

## Download
Get the VPK from the [Releases](https://github.com/AGTS10k/Gish-vita-revibed/releases) section. If you have the original Gish Vita port by isage installed, this VPK will install over it.

You will need data files from Gish 1.6 (non-steam, MS Windows), Gish 1.53 (non-Steam, Linux) or Gish 1.7 (Steam version) to play the game.
Steam 1.7 can be obtained by selecting `version170` in "betas".

Copy all folders inside the game's installed folder to `ux0:/data/gish/`.

## Screenshots
<img width="960" height="544" alt="Title screen" src="https://github.com/user-attachments/assets/2cfcc314-420d-4a5a-b8c1-0f00e5f36515" /><img width="960" height="544" alt="The Sewers of Dross level" src="https://github.com/user-attachments/assets/ea1ffef9-5e99-41c5-9ec4-edd51c7bdced" /><img width="960" height="544" alt="The Forlorn Hollow level" src="https://github.com/user-attachments/assets/ef62848a-38da-45be-9a16-1aa2d05204b4" /><img width="960" height="544" alt="The 7 Planes of Hehenna level" src="https://github.com/user-attachments/assets/bf7dfd48-da75-4ef7-9a51-02c84b33f611" /><img width="960" height="544" alt="The Rapture level" src="https://github.com/user-attachments/assets/f4894709-0d46-4005-8fa2-f0356a03fab3" />

## Credits
* [isage](https://github.com/isage) for the original port.
* [Pickle](https://github.com/Pickle/GishGLES) for OpenGL ES renderer.
* [EXL](https://github.com/EXL/Gish) for improvements.
* [Graphene](https://github.com/GrapheneCt/PVR_PSP2) for PVR_PSP2.
* [Cryptic Sea](https://www.crypticsea.com), Edmund McMillen, Josiah Pisciotta and [Chronic Logic](https://www.chroniclogic.com/index.htm) for the original game.
