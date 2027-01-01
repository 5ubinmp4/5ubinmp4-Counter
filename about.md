# 5ubinmp4 Counter

A lightweight **NaN GD & Antic's Counter** inspired **Frame Window Counter** built for Geometry Dash on Android, Windows, macOS, and iOS.

## Features
- **NaN GD-Style Tiered HUD**: Tracks `240 FPS FP` (1f), `120 FPS FP` (2f), `60 FPS FP` (3-4f), total clicks, and live 240 TPS physics frame.
- **Record Run**: Records your exact 240 TPS click/release inputs while playing.
- **Auto-Count Frame Windows**: Automatically tests shifting each recorded click earlier and later in `PlayLayer` to measure its real survival frame window (`window = latestSafe - earliestSafe + 1`).
- **Replay + Counter Mode**: Plays back your counted run with real-time frame-window popups and optional window ding SFX.
- **Mobile-Optimized**: Zero heavy drop shadows, blur, or particle effects for smooth Android performance.
