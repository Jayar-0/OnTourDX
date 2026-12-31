# On Tour DX v1.4.2 — Vulkan and crash diagnostics

- Vulkan now prefers a compatible dedicated GPU on PCs with more than one graphics chip.
- When Vulkan reports a usable but suboptimal display, the game keeps drawing instead of rebuilding the display every frame. Resizing still works.
- If Vulkan fails to start or display frames, the game tries OpenGL before software rendering. Your saved setting stays the same.
- The launcher keeps local gameplay logs for the last four sessions. This helps investigate sudden exits and slowdowns. The reported crash after about ten minutes is still under investigation.

## Testing on Windows x64

Extract the full setup ZIP to a fresh folder. Open OnTourDX.exe and use your own US YGHE game file. Allow time for the first rebuild. RecompLauncher users should keep their managed installation separate from standalone tests.

Try the same settings, mode and songs for at least 15 minutes. If the game closes or slows down, keep runtime.log from the Logs folder. If you launch again, the previous log becomes runtime-1.log. See [setup help](README.md#setup-help) for the folder location.
