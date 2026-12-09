# Lowballer From Ulaniv (VST3)
by @givenchyshellz

Tempo-synced chopped & screwed beat-lag effect (the Gross Beat setup: 1 beat lag
from beat 2 of the bar = "First", 1 beat lag on the last beat only = "Second").

## Build (Windows)
Push this folder to a GitHub repo -> Actions -> "Build VST3 (Windows)" -> download artifact.
Copy `Lowballer From Ulaniv.vst3` to `C:\Program Files\Common Files\VST3\`, rescan plugins in FL Studio.

Local: `cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release`
