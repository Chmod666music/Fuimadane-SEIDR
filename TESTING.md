# FUIMADANE – SEIÐR 0.1.3 · test build

Intel Mac test for macOS 10.15 Catalina. Built with a 10.15 deployment target, not yet validated on Catalina. These bundles are ad hoc signed and not notarized. If macOS blocks a bundle, please report the message and leave security settings unchanged.
The synth goes on a MIDI track. SEIDR FX needs audio input. Lower the monitoring level before enabling live input. Test with copies of projects. Keep previous bundles outside your scan paths.

Copy complete .clap files or bundles into your user CLAP folder, then rescan.
- Linux: ~/.clap
- Windows: %LOCALAPPDATA%\Programs\Common\CLAP
- macOS: ~/Library/Audio/Plug-Ins/CLAP

VST3 folders are ~/.vst3 on Linux, Common Files/VST3 under Program Files on Windows and ~/Library/Audio/Plug-Ins/VST3 on macOS. Mac Audio Units go in ~/Library/Audio/Plug-Ins/Components. Standalone programs run outside the DAW. Windows builds have no publisher signature. Mac test builds use local ad hoc signatures and are not notarized. OS security checks may prevent launch.

Test both plug-ins on your system. Load a short sample in the synth, play notes, automate a parameter, save and reopen the project. Test live input, Freeze and loop markers in FX. Render frozen audio before closing. A CLAP instance is separate from a VST3 instance.
