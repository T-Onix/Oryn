# Themes

Some themes I made!

## Modern themes

These palettes are included as individual files in [`assets/themes/`](assets/themes/) and are available in the settings panel and `oryn-toggle set-theme`:

| Theme | Palette |
| --- | --- |
| [Nord](assets/themes/nord.css) | Arctic blue-grey with frost blue, aurora purple, and muted green accents |
| [Dracula](assets/themes/dracula.css) | Dark purple-grey with pink, cyan, green, and purple accents |
| [Gruvbox](assets/themes/gruvbox.css) | Warm retro dark palette with orange, yellow, green, and aqua accents |
| [Everforest](assets/themes/everforest.css) | Calm forest green with warm cream text and earthy accents |
| [One Dark](assets/themes/one-dark.css) | Charcoal with blue, purple, and green accents |
| [Monokai](assets/themes/monokai.css) | Warm charcoal with pink, orange, and cyan accents |
| [Kanagawa](assets/themes/kanagawa.css) | Ink-wash dark with wave blue and sakura accents |
| [Solarized Dark](assets/themes/solarized-dark.css) | Deep teal with cyan, blue, and magenta accents |
| [Catppuccin Latte](assets/themes/catppuccin-latte.css) | Light pastel with blue, mauve, and pink accents |
| [Gruvbox Light](assets/themes/gruvbox-light.css) | Warm paper with orange, green, and aqua accents |

The older themes below include their full CSS for reference. The files in `assets/themes/` are the active source for every built-in theme. User themes in `${XDG_DATA_HOME:-$HOME/.local/share}/oryn/themes/` override built-in themes with the same name.

## Noir-esque 
<img width="657" height="369" alt="image" src="https://github.com/user-attachments/assets/4ad8b0c0-b399-4ff8-bb44-6d2a79815779" />


```css

/* ========================================
   Oryn - Noir-esque Theme
   Dark backdrop with cream/gold accents
   Based on retro-futuristic anime aesthetic
   ======================================== */

:root {
    --bg-primary: rgba(25, 25, 25, 0.75);
    --bg-secondary: rgba(30, 30, 30, 0.75);
    --bg-album-cover: rgba(35, 35, 35, 0.85);
    --bg-album-secondary: rgba(40, 40, 40, 0.85);
    --btn-default: rgba(100, 95, 85, 0.85);
    --btn-default-secondary: rgba(90, 85, 75, 0.85);
    --btn-default-hover: rgba(120, 115, 105, 0.92);
    --btn-default-hover-secondary: rgba(110, 105, 95, 0.92);
    --btn-play: rgba(240, 220, 170, 0.95);
    --btn-play-secondary: rgba(230, 210, 160, 0.95);
    --btn-play-hover: rgba(250, 235, 190, 0.98);
    --btn-play-hover-secondary: rgba(245, 225, 180, 0.98);
    --btn-play-active: rgba(220, 200, 150, 0.95);
    --btn-play-active-secondary: rgba(210, 190, 140, 0.95);
    --btn-expand: rgba(255, 170, 80, 0.95);
    --btn-expand-secondary: rgba(245, 160, 70, 0.95);
    --btn-expand-hover: rgba(255, 190, 100, 0.98);
    --btn-expand-hover-secondary: rgba(255, 180, 90, 0.98);
    --btn-expand-active: rgba(235, 150, 60, 0.95);
    --btn-expand-active-secondary: rgba(225, 140, 50, 0.95);
    --progress-bg: rgba(50, 50, 50, 0.25);
    --progress-fill-start: rgba(240, 220, 170, 0.95);
    --progress-fill-end: rgba(255, 170, 80, 0.95);
    --handle-color: rgba(240, 220, 170, 0.98);
    --handle-hover: rgba(250, 235, 190, 1.0);
    --handle-border: rgba(220, 200, 150, 0.5);
    --handle-shadow: rgba(240, 220, 170, 0.5);
    --text-primary: rgba(245, 240, 230, 0.95);
    --text-secondary: rgba(220, 210, 195, 0.85);
    --text-tertiary: rgba(180, 170, 155, 0.75);
    --text-muted: rgba(140, 130, 115, 0.65);
    --border-primary: rgba(100, 95, 85, 0.35);
    --border-button: rgba(90, 85, 75, 0.3);
    --border-button-hover: rgba(120, 115, 105, 0.45);
    --border-play: rgba(240, 220, 170, 0.4);
    --border-play-hover: rgba(250, 235, 190, 0.55);
    --border-expand: rgba(255, 170, 80, 0.4);
    --border-expand-hover: rgba(255, 190, 100, 0.55);
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(240, 220, 170, 0.4);
    --shadow-play-hover: rgba(250, 235, 190, 0.6);
    --shadow-expand: rgba(255, 170, 80, 0.4);
    --shadow-expand-hover: rgba(255, 190, 100, 0.6);
    --shadow-focus: rgba(240, 220, 170, 0.6);
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    --padding-container: 12px;
    --padding-section: 16px;
}

.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(250, 235, 190, 0.98),
        rgba(255, 190, 100, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 10px rgba(240, 220, 170, 0.5);
}
```

## Emerald Splash
<img width="650" height="366" alt="image" src="https://github.com/user-attachments/assets/bc8fd25d-681c-4111-839a-9ab37df626b6" />

```css
/* ========================================
   Oryn - Emerald Splash Theme
   Dark forest with bright emerald/mint accents
   Based on mystical forest aesthetic
   ======================================== */

:root {
    /* Background Colors - Deep Forest */
    --bg-primary: rgba(20, 30, 25, 0.75);
    --bg-secondary: rgba(25, 35, 30, 0.75);
    --bg-album-cover: rgba(30, 40, 35, 0.85);
    --bg-album-secondary: rgba(35, 45, 40, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Forest Floor */
    --btn-default: rgba(70, 90, 75, 0.85);
    --btn-default-secondary: rgba(60, 80, 65, 0.85);
    --btn-default-hover: rgba(90, 110, 95, 0.92);
    --btn-default-hover-secondary: rgba(80, 100, 85, 0.92);
    
    /* Button Colors - Play/Pause - Bright Emerald */
    --btn-play: rgba(50, 255, 150, 0.95);
    --btn-play-secondary: rgba(40, 235, 140, 0.95);
    --btn-play-hover: rgba(70, 255, 170, 0.98);
    --btn-play-hover-secondary: rgba(60, 245, 160, 0.98);
    --btn-play-active: rgba(30, 225, 130, 0.95);
    --btn-play-active-secondary: rgba(20, 205, 120, 0.95);
    
    /* Button Colors - Expand - Mint Glow */
    --btn-expand: rgba(100, 255, 200, 0.95);
    --btn-expand-secondary: rgba(90, 245, 190, 0.95);
    --btn-expand-hover: rgba(120, 255, 220, 0.98);
    --btn-expand-hover-secondary: rgba(110, 255, 210, 0.98);
    --btn-expand-active: rgba(80, 235, 180, 0.95);
    --btn-expand-active-secondary: rgba(70, 225, 170, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(40, 50, 45, 0.25);
    --progress-fill-start: rgba(50, 255, 150, 0.95);
    --progress-fill-end: rgba(100, 255, 200, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(50, 255, 150, 0.98);
    --handle-hover: rgba(70, 255, 170, 1.0);
    --handle-border: rgba(30, 225, 130, 0.5);
    --handle-shadow: rgba(50, 255, 150, 0.5);
    
    /* Text Colors - Bright on dark */
    --text-primary: rgba(230, 250, 240, 0.95);
    --text-secondary: rgba(190, 220, 205, 0.85);
    --text-tertiary: rgba(150, 190, 170, 0.75);
    --text-muted: rgba(110, 150, 130, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(70, 90, 75, 0.35);
    --border-button: rgba(60, 80, 65, 0.3);
    --border-button-hover: rgba(90, 110, 95, 0.45);
    --border-play: rgba(50, 255, 150, 0.4);
    --border-play-hover: rgba(70, 255, 170, 0.55);
    --border-expand: rgba(100, 255, 200, 0.4);
    --border-expand-hover: rgba(120, 255, 220, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(50, 255, 150, 0.5);
    --shadow-play-hover: rgba(70, 255, 170, 0.7);
    --shadow-expand: rgba(100, 255, 200, 0.5);
    --shadow-expand-hover: rgba(120, 255, 220, 0.7);
    --shadow-focus: rgba(50, 255, 150, 0.7);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - bright emerald to mint gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(70, 255, 170, 0.98),
        rgba(120, 255, 220, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 12px rgba(50, 255, 150, 0.6);
}
```

## Pink Europa

<img width="651" height="363" alt="image" src="https://github.com/user-attachments/assets/77262d51-8916-447c-9c42-30ca425fcd24" />

```css
/* ========================================
   Oryn - Pink Europa Theme
   Dark silhouettes with pink/peach sunset glow
   Based on lo-fi aesthetic
   ======================================== */

:root {
    /* Background Colors - Evening Sky */
    --bg-primary: rgba(40, 45, 60, 0.75);
    --bg-secondary: rgba(45, 50, 65, 0.75);
    --bg-album-cover: rgba(50, 55, 70, 0.85);
    --bg-album-secondary: rgba(55, 60, 75, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Dusk Gray */
    --btn-default: rgba(90, 85, 100, 0.85);
    --btn-default-secondary: rgba(80, 75, 90, 0.85);
    --btn-default-hover: rgba(110, 105, 120, 0.92);
    --btn-default-hover-secondary: rgba(100, 95, 110, 0.92);
    
    /* Button Colors - Play/Pause - Sunset Pink */
    --btn-play: rgba(255, 150, 180, 0.95);
    --btn-play-secondary: rgba(245, 140, 170, 0.95);
    --btn-play-hover: rgba(255, 170, 195, 0.98);
    --btn-play-hover-secondary: rgba(255, 160, 185, 0.98);
    --btn-play-active: rgba(235, 130, 160, 0.95);
    --btn-play-active-secondary: rgba(225, 120, 150, 0.95);
    
    /* Button Colors - Expand - Peach Glow */
    --btn-expand: rgba(255, 180, 140, 0.95);
    --btn-expand-secondary: rgba(245, 170, 130, 0.95);
    --btn-expand-hover: rgba(255, 200, 160, 0.98);
    --btn-expand-hover-secondary: rgba(255, 190, 150, 0.98);
    --btn-expand-active: rgba(235, 160, 120, 0.95);
    --btn-expand-active-secondary: rgba(225, 150, 110, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(60, 60, 80, 0.25);
    --progress-fill-start: rgba(255, 150, 180, 0.95);
    --progress-fill-end: rgba(255, 180, 140, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 150, 180, 0.98);
    --handle-hover: rgba(255, 170, 195, 1.0);
    --handle-border: rgba(235, 130, 160, 0.5);
    --handle-shadow: rgba(255, 150, 180, 0.5);
    
    /* Text Colors - Soft on dark */
    --text-primary: rgba(250, 240, 245, 0.95);
    --text-secondary: rgba(220, 205, 215, 0.85);
    --text-tertiary: rgba(180, 165, 180, 0.75);
    --text-muted: rgba(140, 125, 145, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(90, 85, 100, 0.35);
    --border-button: rgba(80, 75, 90, 0.3);
    --border-button-hover: rgba(110, 105, 120, 0.45);
    --border-play: rgba(255, 150, 180, 0.4);
    --border-play-hover: rgba(255, 170, 195, 0.55);
    --border-expand: rgba(255, 180, 140, 0.4);
    --border-expand-hover: rgba(255, 200, 160, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(255, 150, 180, 0.4);
    --shadow-play-hover: rgba(255, 170, 195, 0.6);
    --shadow-expand: rgba(255, 180, 140, 0.4);
    --shadow-expand-hover: rgba(255, 200, 160, 0.6);
    --shadow-focus: rgba(255, 150, 180, 0.6);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - pink to peach sunset gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 170, 195, 0.98),
        rgba(255, 200, 160, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 10px rgba(255, 150, 180, 0.5);
}
```

## Lucid Dreaming

<img width="664" height="372" alt="image" src="https://github.com/user-attachments/assets/ef3b376c-dcaa-4412-bdee-0f669ef5e8da" />


```css
/* ========================================
   Oryn - Lucid Dreaming Theme
   Dark base with vibrant pink/purple/cyan retro vibes
   Based on 80s/90s nostalgia aesthetic
   ======================================== */

:root {
    /* Background Colors - Vintage Dark */
    --bg-primary: rgba(35, 30, 50, 0.75);
    --bg-secondary: rgba(40, 35, 55, 0.75);
    --bg-album-cover: rgba(45, 40, 60, 0.85);
    --bg-album-secondary: rgba(50, 45, 65, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Purple Base */
    --btn-default: rgba(120, 80, 140, 0.85);
    --btn-default-secondary: rgba(110, 70, 130, 0.85);
    --btn-default-hover: rgba(140, 100, 160, 0.92);
    --btn-default-hover-secondary: rgba(130, 90, 150, 0.92);
    
    /* Button Colors - Play/Pause - Hot Pink */
    --btn-play: rgba(255, 80, 150, 0.95);
    --btn-play-secondary: rgba(245, 70, 140, 0.95);
    --btn-play-hover: rgba(255, 100, 170, 0.98);
    --btn-play-hover-secondary: rgba(255, 90, 160, 0.98);
    --btn-play-active: rgba(235, 60, 130, 0.95);
    --btn-play-active-secondary: rgba(225, 50, 120, 0.95);
    
    /* Button Colors - Expand - Cyan Accent */
    --btn-expand: rgba(100, 220, 255, 0.95);
    --btn-expand-secondary: rgba(90, 210, 245, 0.95);
    --btn-expand-hover: rgba(120, 240, 255, 0.98);
    --btn-expand-hover-secondary: rgba(110, 230, 255, 0.98);
    --btn-expand-active: rgba(80, 200, 235, 0.95);
    --btn-expand-active-secondary: rgba(70, 190, 225, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(60, 50, 80, 0.25);
    --progress-fill-start: rgba(255, 80, 150, 0.95);
    --progress-fill-end: rgba(100, 220, 255, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 80, 150, 0.98);
    --handle-hover: rgba(255, 100, 170, 1.0);
    --handle-border: rgba(235, 60, 130, 0.5);
    --handle-shadow: rgba(255, 80, 150, 0.6);
    
    /* Text Colors - Vibrant retro */
    --text-primary: rgba(255, 240, 250, 0.95);
    --text-secondary: rgba(230, 210, 230, 0.85);
    --text-tertiary: rgba(190, 170, 200, 0.75);
    --text-muted: rgba(150, 130, 170, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(120, 80, 140, 0.35);
    --border-button: rgba(110, 70, 130, 0.3);
    --border-button-hover: rgba(140, 100, 160, 0.45);
    --border-play: rgba(255, 80, 150, 0.4);
    --border-play-hover: rgba(255, 100, 170, 0.55);
    --border-expand: rgba(100, 220, 255, 0.4);
    --border-expand-hover: rgba(120, 240, 255, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(255, 80, 150, 0.5);
    --shadow-play-hover: rgba(255, 100, 170, 0.7);
    --shadow-expand: rgba(100, 220, 255, 0.5);
    --shadow-expand-hover: rgba(120, 240, 255, 0.7);
    --shadow-focus: rgba(255, 150, 200, 0.6);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - retro pink to cyan gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 100, 170, 0.98),
        rgba(180, 120, 255, 0.98),
        rgba(120, 240, 255, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 12px rgba(255, 150, 200, 0.6);
}
```

## Neo-Lights

<img width="734" height="364" alt="image" src="https://github.com/user-attachments/assets/8878a99b-9f26-4cca-a35c-e0c4cacec0b0" />

```css
/* ========================================
   Oryn - Neo-Lights Theme
   Dark base with vibrant multi-color neon accents
   Based on futuristic city aesthetic
   ======================================== */

:root {
    /* Background Colors - Deep Night */
    --bg-primary: rgba(25, 35, 45, 0.75);
    --bg-secondary: rgba(30, 40, 50, 0.75);
    --bg-album-cover: rgba(35, 45, 55, 0.85);
    --bg-album-secondary: rgba(40, 50, 60, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Teal Base */
    --btn-default: rgba(60, 120, 140, 0.85);
    --btn-default-secondary: rgba(50, 110, 130, 0.85);
    --btn-default-hover: rgba(80, 140, 160, 0.92);
    --btn-default-hover-secondary: rgba(70, 130, 150, 0.92);
    
    /* Button Colors - Play/Pause - Hot Pink/Orange */
    --btn-play: rgba(255, 100, 150, 0.95);
    --btn-play-secondary: rgba(255, 140, 80, 0.95);
    --btn-play-hover: rgba(255, 120, 170, 0.98);
    --btn-play-hover-secondary: rgba(255, 160, 100, 0.98);
    --btn-play-active: rgba(235, 80, 130, 0.95);
    --btn-play-active-secondary: rgba(245, 120, 60, 0.95);
    
    /* Button Colors - Expand - Cyan Glow */
    --btn-expand: rgba(50, 200, 255, 0.95);
    --btn-expand-secondary: rgba(80, 220, 255, 0.95);
    --btn-expand-hover: rgba(70, 220, 255, 0.98);
    --btn-expand-hover-secondary: rgba(100, 240, 255, 0.98);
    --btn-expand-active: rgba(30, 180, 235, 0.95);
    --btn-expand-active-secondary: rgba(60, 200, 245, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(40, 55, 70, 0.25);
    --progress-fill-start: rgba(255, 100, 150, 0.95);
    --progress-fill-end: rgba(50, 200, 255, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 100, 150, 0.98);
    --handle-hover: rgba(255, 120, 170, 1.0);
    --handle-border: rgba(235, 80, 130, 0.5);
    --handle-shadow: rgba(255, 100, 150, 0.6);
    
    /* Text Colors - Bright neon */
    --text-primary: rgba(240, 250, 255, 0.95);
    --text-secondary: rgba(200, 220, 235, 0.85);
    --text-tertiary: rgba(150, 180, 210, 0.75);
    --text-muted: rgba(110, 140, 170, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(60, 120, 140, 0.35);
    --border-button: rgba(50, 110, 130, 0.3);
    --border-button-hover: rgba(80, 140, 160, 0.45);
    --border-play: rgba(255, 100, 150, 0.4);
    --border-play-hover: rgba(255, 120, 170, 0.55);
    --border-expand: rgba(50, 200, 255, 0.4);
    --border-expand-hover: rgba(70, 220, 255, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(255, 100, 150, 0.5);
    --shadow-play-hover: rgba(255, 120, 170, 0.7);
    --shadow-expand: rgba(50, 200, 255, 0.5);
    --shadow-expand-hover: rgba(70, 220, 255, 0.7);
    --shadow-focus: rgba(255, 100, 200, 0.6);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - vibrant multi-color gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 120, 170, 0.98),
        rgba(255, 160, 100, 0.98),
        rgba(70, 220, 255, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 12px rgba(255, 100, 200, 0.6);
}
```

## Midnight City

<img width="638" height="358" alt="image" src="https://github.com/user-attachments/assets/73c41c8a-2aa3-4bc9-83bc-868da0344277" />

```css
/* ========================================
   Oryn - Midnight City Theme
   Dark cityscape with bright blue accents
   Based on urban nightscape aesthetic
   ======================================== */

:root {
    /* Background Colors - Deep Night City */
    --bg-primary: rgba(20, 25, 30, 0.75);
    --bg-secondary: rgba(25, 30, 35, 0.75);
    --bg-album-cover: rgba(30, 35, 40, 0.85);
    --bg-album-secondary: rgba(35, 40, 45, 0.85);
    
    /* Button Colors - Default (Prev/Next) - City Lights */
    --btn-default: rgba(70, 85, 100, 0.85);
    --btn-default-secondary: rgba(60, 75, 90, 0.85);
    --btn-default-hover: rgba(90, 105, 120, 0.92);
    --btn-default-hover-secondary: rgba(80, 95, 110, 0.92);
    
    /* Button Colors - Play/Pause - Electric Blue */
    --btn-play: rgba(50, 150, 255, 0.95);
    --btn-play-secondary: rgba(40, 130, 235, 0.95);
    --btn-play-hover: rgba(70, 170, 255, 0.98);
    --btn-play-hover-secondary: rgba(60, 150, 245, 0.98);
    --btn-play-active: rgba(30, 130, 225, 0.95);
    --btn-play-active-secondary: rgba(20, 110, 205, 0.95);
    
    /* Button Colors - Expand - Amber Glow */
    --btn-expand: rgba(255, 180, 50, 0.95);
    --btn-expand-secondary: rgba(245, 160, 40, 0.95);
    --btn-expand-hover: rgba(255, 200, 70, 0.98);
    --btn-expand-hover-secondary: rgba(255, 180, 60, 0.98);
    --btn-expand-active: rgba(235, 160, 30, 0.95);
    --btn-expand-active-secondary: rgba(215, 140, 20, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(40, 50, 60, 0.25);
    --progress-fill-start: rgba(50, 150, 255, 0.95);
    --progress-fill-end: rgba(255, 180, 50, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(50, 150, 255, 0.98);
    --handle-hover: rgba(70, 170, 255, 1.0);
    --handle-border: rgba(30, 130, 225, 0.5);
    --handle-shadow: rgba(50, 150, 255, 0.5);
    
    /* Text Colors - Bright on dark */
    --text-primary: rgba(240, 245, 250, 0.95);
    --text-secondary: rgba(200, 210, 220, 0.85);
    --text-tertiary: rgba(160, 180, 200, 0.75);
    --text-muted: rgba(120, 140, 160, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(70, 85, 100, 0.35);
    --border-button: rgba(60, 75, 90, 0.3);
    --border-button-hover: rgba(90, 105, 120, 0.45);
    --border-play: rgba(50, 150, 255, 0.4);
    --border-play-hover: rgba(70, 170, 255, 0.55);
    --border-expand: rgba(255, 180, 50, 0.4);
    --border-expand-hover: rgba(255, 200, 70, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(50, 150, 255, 0.4);
    --shadow-play-hover: rgba(70, 170, 255, 0.6);
    --shadow-expand: rgba(255, 180, 50, 0.4);
    --shadow-expand-hover: rgba(255, 200, 70, 0.6);
    --shadow-focus: rgba(50, 150, 255, 0.6);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - bright city lights against dark */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(70, 170, 255, 0.98),
        rgba(255, 200, 70, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 8px rgba(50, 150, 255, 0.6);
}
```

## DeathStar

<img width="652" height="366" alt="image" src="https://github.com/user-attachments/assets/dd31d18f-5be3-467f-a2c2-27567df27636" />


```css
/* ========================================
   Oryn - DeathStar Theme
   Dark smoky background with silver/cyan accents
   Based on racing/motorsport aesthetic
   ======================================== */

:root {
    /* Background Colors - Smoky Track */
    --bg-primary: rgba(30, 35, 40, 0.75);
    --bg-secondary: rgba(35, 40, 45, 0.75);
    --bg-album-cover: rgba(40, 45, 50, 0.85);
    --bg-album-secondary: rgba(45, 50, 55, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Titanium */
    --btn-default: rgba(100, 110, 120, 0.85);
    --btn-default-secondary: rgba(90, 100, 110, 0.85);
    --btn-default-hover: rgba(120, 130, 140, 0.92);
    --btn-default-hover-secondary: rgba(110, 120, 130, 0.92);
    
    /* Button Colors - Play/Pause - Silver Chrome */
    --btn-play: rgba(180, 200, 220, 0.95);
    --btn-play-secondary: rgba(170, 190, 210, 0.95);
    --btn-play-hover: rgba(200, 220, 240, 0.98);
    --btn-play-hover-secondary: rgba(190, 210, 230, 0.98);
    --btn-play-active: rgba(160, 180, 200, 0.95);
    --btn-play-active-secondary: rgba(150, 170, 190, 0.95);
    
    /* Button Colors - Expand - Cyan Glow */
    --btn-expand: rgba(80, 200, 220, 0.95);
    --btn-expand-secondary: rgba(70, 190, 210, 0.95);
    --btn-expand-hover: rgba(100, 220, 240, 0.98);
    --btn-expand-hover-secondary: rgba(90, 210, 230, 0.98);
    --btn-expand-active: rgba(60, 180, 200, 0.95);
    --btn-expand-active-secondary: rgba(50, 170, 190, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(50, 55, 60, 0.25);
    --progress-fill-start: rgba(180, 200, 220, 0.95);
    --progress-fill-end: rgba(80, 200, 220, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(180, 200, 220, 0.98);
    --handle-hover: rgba(200, 220, 240, 1.0);
    --handle-border: rgba(160, 180, 200, 0.5);
    --handle-shadow: rgba(180, 200, 220, 0.5);
    
    /* Text Colors - Metallic bright */
    --text-primary: rgba(240, 245, 250, 0.95);
    --text-secondary: rgba(200, 210, 220, 0.85);
    --text-tertiary: rgba(160, 175, 190, 0.75);
    --text-muted: rgba(120, 135, 150, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(100, 110, 120, 0.35);
    --border-button: rgba(90, 100, 110, 0.3);
    --border-button-hover: rgba(120, 130, 140, 0.45);
    --border-play: rgba(180, 200, 220, 0.4);
    --border-play-hover: rgba(200, 220, 240, 0.55);
    --border-expand: rgba(80, 200, 220, 0.4);
    --border-expand-hover: rgba(100, 220, 240, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.4);
    --shadow-button: rgba(0, 0, 0, 0.3);
    --shadow-play: rgba(180, 200, 220, 0.4);
    --shadow-play-hover: rgba(200, 220, 240, 0.6);
    --shadow-expand: rgba(80, 200, 220, 0.4);
    --shadow-expand-hover: rgba(100, 220, 240, 0.6);
    --shadow-focus: rgba(180, 200, 220, 0.6);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - silver to cyan gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(200, 220, 240, 0.98),
        rgba(100, 220, 240, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 10px rgba(180, 200, 220, 0.5);
}
```

## OCTANE

For my GOAT Don Toliver, a special theme for his upcoming album, OCTANE.

<img width="629" height="351" alt="image" src="https://github.com/user-attachments/assets/452c70b4-b2e3-436b-8b43-1c5aea147d25" />

```css
/* ========================================
   Oryn - OCTANE Theme
   Pure black and white with bright white accents
   Based on minimalist artistic aesthetic
   ======================================== */

:root {
    /* Background Colors - Deep Black */
    --bg-primary: rgba(10, 10, 10, 0.75);
    --bg-secondary: rgba(15, 15, 15, 0.75);
    --bg-album-cover: rgba(20, 20, 20, 0.85);
    --bg-album-secondary: rgba(25, 25, 25, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Soft White */
    --btn-default: rgba(200, 200, 200, 0.85);
    --btn-default-secondary: rgba(190, 190, 190, 0.85);
    --btn-default-hover: rgba(220, 220, 220, 0.92);
    --btn-default-hover-secondary: rgba(210, 210, 210, 0.92);
    
    /* Button Colors - Play/Pause - Bright White */
    --btn-play: rgba(255, 255, 255, 0.95);
    --btn-play-secondary: rgba(245, 245, 245, 0.95);
    --btn-play-hover: rgba(255, 255, 255, 0.98);
    --btn-play-hover-secondary: rgba(250, 250, 250, 0.98);
    --btn-play-active: rgba(230, 230, 230, 0.95);
    --btn-play-active-secondary: rgba(220, 220, 220, 0.95);
    
    /* Button Colors - Expand - Cool White */
    --btn-expand: rgba(235, 235, 240, 0.95);
    --btn-expand-secondary: rgba(225, 225, 235, 0.95);
    --btn-expand-hover: rgba(245, 245, 250, 0.98);
    --btn-expand-hover-secondary: rgba(240, 240, 245, 0.98);
    --btn-expand-active: rgba(215, 215, 225, 0.95);
    --btn-expand-active-secondary: rgba(205, 205, 220, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(40, 40, 40, 0.25);
    --progress-fill-start: rgba(255, 255, 255, 0.95);
    --progress-fill-end: rgba(200, 200, 200, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 255, 255, 0.98);
    --handle-hover: rgba(255, 255, 255, 1.0);
    --handle-border: rgba(230, 230, 230, 0.5);
    --handle-shadow: rgba(255, 255, 255, 0.6);
    
    /* Text Colors - Bright white on pure black */
    --text-primary: rgba(255, 255, 255, 0.95);
    --text-secondary: rgba(230, 230, 230, 0.85);
    --text-tertiary: rgba(200, 200, 200, 0.75);
    --text-muted: rgba(160, 160, 160, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(80, 80, 80, 0.35);
    --border-button: rgba(100, 100, 100, 0.3);
    --border-button-hover: rgba(120, 120, 120, 0.45);
    --border-play: rgba(255, 255, 255, 0.4);
    --border-play-hover: rgba(255, 255, 255, 0.55);
    --border-expand: rgba(235, 235, 240, 0.4);
    --border-expand-hover: rgba(245, 245, 250, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.5);
    --shadow-button: rgba(0, 0, 0, 0.4);
    --shadow-play: rgba(255, 255, 255, 0.5);
    --shadow-play-hover: rgba(255, 255, 255, 0.7);
    --shadow-expand: rgba(235, 235, 240, 0.5);
    --shadow-expand-hover: rgba(245, 245, 250, 0.7);
    --shadow-focus: rgba(255, 255, 255, 0.7);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - pure white with strong glow */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 255, 255, 0.98),
        rgba(230, 230, 230, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 15px rgba(255, 255, 255, 0.8),
                0 0 8px rgba(255, 255, 255, 0.6);
}
```

## Prismarine Wave

<img width="719" height="474" alt="2026-02-06 19-44-05" src="https://github.com/user-attachments/assets/fc3add80-49cc-459c-a977-c2158d0668a0" />

```css
/* ========================================
   Oryn - Prismarine Wave Theme
   Inspired by turquoise ocean waves
   ======================================== */

:root {
    /* Background Colors - Deep Ocean */
    --bg-primary: rgba(10, 25, 30, 0.75);
    --bg-secondary: rgba(15, 35, 40, 0.75);
    --bg-album-cover: rgba(20, 40, 48, 0.85);
    --bg-album-secondary: rgba(25, 48, 55, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Sea Foam */
    --btn-default: rgba(120, 180, 190, 0.85);
    --btn-default-secondary: rgba(110, 170, 180, 0.85);
    --btn-default-hover: rgba(140, 200, 210, 0.92);
    --btn-default-hover-secondary: rgba(130, 190, 200, 0.92);
    
    /* Button Colors - Play/Pause - Bright Turquoise */
    --btn-play: rgba(60, 220, 240, 0.95);
    --btn-play-secondary: rgba(50, 200, 220, 0.95);
    --btn-play-hover: rgba(80, 240, 255, 0.98);
    --btn-play-hover-secondary: rgba(70, 230, 245, 0.98);
    --btn-play-active: rgba(40, 190, 210, 0.95);
    --btn-play-active-secondary: rgba(30, 170, 190, 0.95);
    
    /* Button Colors - Expand - Deep Teal */
    --btn-expand: rgba(40, 160, 180, 0.95);
    --btn-expand-secondary: rgba(35, 145, 165, 0.95);
    --btn-expand-hover: rgba(60, 180, 200, 0.98);
    --btn-expand-hover-secondary: rgba(50, 170, 190, 0.98);
    --btn-expand-active: rgba(30, 140, 160, 0.95);
    --btn-expand-active-secondary: rgba(25, 125, 145, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(30, 60, 70, 0.25);
    --progress-fill-start: rgba(60, 220, 240, 0.95);
    --progress-fill-end: rgba(40, 160, 180, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(60, 220, 240, 0.98);
    --handle-hover: rgba(80, 240, 255, 1.0);
    --handle-border: rgba(40, 190, 210, 0.5);
    --handle-shadow: rgba(60, 220, 240, 0.6);
    
    /* Text Colors - Bright aqua on dark */
    --text-primary: rgba(220, 250, 255, 0.95);
    --text-secondary: rgba(180, 230, 240, 0.85);
    --text-tertiary: rgba(140, 200, 215, 0.75);
    --text-muted: rgba(100, 160, 175, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(60, 120, 135, 0.35);
    --border-button: rgba(80, 140, 155, 0.3);
    --border-button-hover: rgba(100, 160, 175, 0.45);
    --border-play: rgba(60, 220, 240, 0.4);
    --border-play-hover: rgba(80, 240, 255, 0.55);
    --border-expand: rgba(40, 160, 180, 0.4);
    --border-expand-hover: rgba(60, 180, 200, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.5);
    --shadow-button: rgba(0, 0, 0, 0.4);
    --shadow-play: rgba(60, 220, 240, 0.5);
    --shadow-play-hover: rgba(80, 240, 255, 0.7);
    --shadow-expand: rgba(40, 160, 180, 0.5);
    --shadow-expand-hover: rgba(60, 180, 200, 0.7);
    --shadow-focus: rgba(60, 220, 240, 0.7);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - bright turquoise wave gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(80, 240, 255, 0.98),
        rgba(40, 180, 200, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 15px rgba(60, 220, 240, 0.8),
                0 0 8px rgba(80, 240, 255, 0.6);
}
```

## Purple Sunset

<img width="868" height="487" alt="image" src="https://github.com/user-attachments/assets/05213cef-29ca-41fc-ac6c-17c38da97ec5" />

```css
/* ========================================
   Oryn - Purple Sunset Theme
   Inspired by purple/pink portal with blue depths
   ======================================== */

:root {
    /* Background Colors - Deep Void */
    --bg-primary: rgba(15, 12, 30, 0.75);
    --bg-secondary: rgba(20, 18, 40, 0.75);
    --bg-album-cover: rgba(25, 22, 48, 0.85);
    --bg-album-secondary: rgba(30, 28, 55, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Mystic Purple */
    --btn-default: rgba(140, 100, 180, 0.85);
    --btn-default-secondary: rgba(130, 90, 170, 0.85);
    --btn-default-hover: rgba(160, 120, 200, 0.92);
    --btn-default-hover-secondary: rgba(150, 110, 190, 0.92);
    
    /* Button Colors - Play/Pause - Bright Pink Portal */
    --btn-play: rgba(255, 100, 200, 0.95);
    --btn-play-secondary: rgba(240, 80, 180, 0.95);
    --btn-play-hover: rgba(255, 120, 215, 0.98);
    --btn-play-hover-secondary: rgba(255, 110, 205, 0.98);
    --btn-play-active: rgba(230, 70, 170, 0.95);
    --btn-play-active-secondary: rgba(220, 60, 160, 0.95);
    
    /* Button Colors - Expand - Deep Violet */
    --btn-expand: rgba(120, 60, 200, 0.95);
    --btn-expand-secondary: rgba(110, 50, 190, 0.95);
    --btn-expand-hover: rgba(140, 80, 220, 0.98);
    --btn-expand-hover-secondary: rgba(130, 70, 210, 0.98);
    --btn-expand-active: rgba(100, 40, 180, 0.95);
    --btn-expand-active-secondary: rgba(90, 35, 170, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(40, 30, 60, 0.25);
    --progress-fill-start: rgba(255, 100, 200, 0.95);
    --progress-fill-end: rgba(120, 60, 200, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 100, 200, 0.98);
    --handle-hover: rgba(255, 120, 215, 1.0);
    --handle-border: rgba(230, 70, 170, 0.5);
    --handle-shadow: rgba(255, 100, 200, 0.6);
    
    /* Text Colors - Soft pink/purple on dark */
    --text-primary: rgba(255, 220, 245, 0.95);
    --text-secondary: rgba(230, 190, 220, 0.85);
    --text-tertiary: rgba(200, 160, 195, 0.75);
    --text-muted: rgba(160, 120, 165, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(100, 70, 140, 0.35);
    --border-button: rgba(120, 85, 160, 0.3);
    --border-button-hover: rgba(140, 100, 180, 0.45);
    --border-play: rgba(255, 100, 200, 0.4);
    --border-play-hover: rgba(255, 120, 215, 0.55);
    --border-expand: rgba(120, 60, 200, 0.4);
    --border-expand-hover: rgba(140, 80, 220, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.6);
    --shadow-button: rgba(0, 0, 0, 0.5);
    --shadow-play: rgba(255, 100, 200, 0.5);
    --shadow-play-hover: rgba(255, 120, 215, 0.7);
    --shadow-expand: rgba(120, 60, 200, 0.5);
    --shadow-expand-hover: rgba(140, 80, 220, 0.7);
    --shadow-focus: rgba(255, 100, 200, 0.7);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - mystic portal glow */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 120, 215, 0.98),
        rgba(180, 100, 220, 0.98),
        rgba(140, 80, 220, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 16px rgba(255, 100, 200, 0.8),
                0 0 10px rgba(140, 80, 220, 0.6);
}
```

## Love Sick

<img width="727" height="483" alt="2026-02-18 11-12-27" src="https://github.com/user-attachments/assets/96355d03-dc2a-44b3-aa84-6ab58004d89f" />

```css

:root {
    /* Background Colors - Rainy Night */
    --bg-primary: rgba(20, 25, 35, 0.75);
    --bg-secondary: rgba(25, 30, 40, 0.75);
    --bg-album-cover: rgba(30, 35, 45, 0.85);
    --bg-album-secondary: rgba(35, 40, 50, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Cool Steel Blue */
    --btn-default: rgba(100, 120, 150, 0.85);
    --btn-default-secondary: rgba(90, 110, 140, 0.85);
    --btn-default-hover: rgba(120, 140, 170, 0.92);
    --btn-default-hover-secondary: rgba(110, 130, 160, 0.92);
    
    /* Button Colors - Play/Pause - Hot Pink Neon */
    --btn-play: rgba(255, 80, 180, 0.95);
    --btn-play-secondary: rgba(240, 60, 160, 0.95);
    --btn-play-hover: rgba(255, 100, 195, 0.98);
    --btn-play-hover-secondary: rgba(255, 90, 185, 0.98);
    --btn-play-active: rgba(230, 50, 150, 0.95);
    --btn-play-active-secondary: rgba(210, 40, 130, 0.95);
    
    /* Button Colors - Expand - Warm Orange Neon */
    --btn-expand: rgba(255, 150, 80, 0.95);
    --btn-expand-secondary: rgba(245, 130, 60, 0.95);
    --btn-expand-hover: rgba(255, 170, 100, 0.98);
    --btn-expand-hover-secondary: rgba(255, 160, 90, 0.98);
    --btn-expand-active: rgba(235, 120, 50, 0.95);
    --btn-expand-active-secondary: rgba(220, 110, 40, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(50, 60, 75, 0.25);
    --progress-fill-start: rgba(255, 80, 180, 0.95);
    --progress-fill-end: rgba(255, 150, 80, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 80, 180, 0.98);
    --handle-hover: rgba(255, 100, 195, 1.0);
    --handle-border: rgba(230, 50, 150, 0.5);
    --handle-shadow: rgba(255, 80, 180, 0.7);
    
    /* Text Colors - Bright on dark rain */
    --text-primary: rgba(240, 245, 255, 0.95);
    --text-secondary: rgba(210, 220, 235, 0.85);
    --text-tertiary: rgba(170, 185, 210, 0.75);
    --text-muted: rgba(130, 145, 175, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(80, 95, 120, 0.35);
    --border-button: rgba(100, 115, 140, 0.3);
    --border-button-hover: rgba(120, 135, 160, 0.45);
    --border-play: rgba(255, 80, 180, 0.4);
    --border-play-hover: rgba(255, 100, 195, 0.55);
    --border-expand: rgba(255, 150, 80, 0.4);
    --border-expand-hover: rgba(255, 170, 100, 0.55);
    
    /* Shadow Colors - Neon glow */
    --shadow-default: rgba(0, 0, 0, 0.5);
    --shadow-button: rgba(0, 0, 0, 0.4);
    --shadow-play: rgba(255, 80, 180, 0.6);
    --shadow-play-hover: rgba(255, 100, 195, 0.8);
    --shadow-expand: rgba(255, 150, 80, 0.6);
    --shadow-expand-hover: rgba(255, 170, 100, 0.8);
    --shadow-focus: rgba(255, 80, 180, 0.8);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - neon shop sign glow */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 100, 195, 0.98),
        rgba(255, 170, 100, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 16px rgba(255, 80, 180, 0.8),
                0 0 10px rgba(255, 150, 80, 0.6);
}
```

## Pink Punk

<img width="664" height="368" alt="2026-02-18 11-15-26" src="https://github.com/user-attachments/assets/ef4914b0-8fda-4b10-9a9f-00e220a9644a" />

```css


:root {
    /* Background Colors - Soft Pink Clouds */
    --bg-primary: rgba(255, 230, 240, 0.75);
    --bg-secondary: rgba(255, 220, 235, 0.75);
    --bg-album-cover: rgba(255, 210, 230, 0.85);
    --bg-album-secondary: rgba(255, 200, 225, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Soft Rose */
    --btn-default: rgba(255, 180, 210, 0.85);
    --btn-default-secondary: rgba(245, 170, 200, 0.85);
    --btn-default-hover: rgba(255, 200, 225, 0.92);
    --btn-default-hover-secondary: rgba(255, 190, 215, 0.92);
    
    /* Button Colors - Play/Pause - Hot Pink */
    --btn-play: rgba(255, 60, 150, 0.95);
    --btn-play-secondary: rgba(240, 50, 135, 0.95);
    --btn-play-hover: rgba(255, 80, 165, 0.98);
    --btn-play-hover-secondary: rgba(255, 70, 155, 0.98);
    --btn-play-active: rgba(230, 45, 125, 0.95);
    --btn-play-active-secondary: rgba(215, 40, 115, 0.95);
    
    /* Button Colors - Expand - Magenta */
    --btn-expand: rgba(230, 80, 180, 0.95);
    --btn-expand-secondary: rgba(220, 70, 170, 0.95);
    --btn-expand-hover: rgba(245, 100, 195, 0.98);
    --btn-expand-hover-secondary: rgba(235, 90, 185, 0.98);
    --btn-expand-active: rgba(210, 60, 160, 0.95);
    --btn-expand-active-secondary: rgba(200, 50, 150, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(255, 200, 220, 0.25);
    --progress-fill-start: rgba(255, 60, 150, 0.95);
    --progress-fill-end: rgba(230, 80, 180, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 60, 150, 0.98);
    --handle-hover: rgba(255, 80, 165, 1.0);
    --handle-border: rgba(230, 45, 125, 0.5);
    --handle-shadow: rgba(255, 60, 150, 0.6);
    
    /* Text Colors - Dark on light pink */
    --text-primary: rgba(80, 30, 50, 0.95);
    --text-secondary: rgba(100, 45, 65, 0.85);
    --text-tertiary: rgba(130, 70, 90, 0.75);
    --text-muted: rgba(160, 100, 120, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(255, 150, 190, 0.35);
    --border-button: rgba(255, 130, 175, 0.3);
    --border-button-hover: rgba(255, 110, 160, 0.45);
    --border-play: rgba(255, 60, 150, 0.4);
    --border-play-hover: rgba(255, 80, 165, 0.55);
    --border-expand: rgba(230, 80, 180, 0.4);
    --border-expand-hover: rgba(245, 100, 195, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.15);
    --shadow-button: rgba(0, 0, 0, 0.1);
    --shadow-play: rgba(255, 60, 150, 0.4);
    --shadow-play-hover: rgba(255, 80, 165, 0.6);
    --shadow-expand: rgba(230, 80, 180, 0.4);
    --shadow-expand-hover: rgba(245, 100, 195, 0.6);
    --shadow-focus: rgba(255, 60, 150, 0.6);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - sakura petal gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 80, 165, 0.98),
        rgba(245, 100, 195, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 12px rgba(255, 60, 150, 0.5);
}

```

## Glacier

<img width="657" height="369" alt="2026-02-18 11-17-29" src="https://github.com/user-attachments/assets/99e3005c-a272-4b76-a6ef-c6afa7579fa6" />

```css

:root {
    /* Background Colors - Icy White */
    --bg-primary: rgba(230, 240, 245, 0.75);
    --bg-secondary: rgba(220, 235, 242, 0.75);
    --bg-album-cover: rgba(210, 230, 240, 0.85);
    --bg-album-secondary: rgba(200, 225, 238, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Ice Blue */
    --btn-default: rgba(160, 200, 220, 0.85);
    --btn-default-secondary: rgba(150, 190, 210, 0.85);
    --btn-default-hover: rgba(180, 215, 235, 0.92);
    --btn-default-hover-secondary: rgba(170, 205, 225, 0.92);
    
    /* Button Colors - Play/Pause - Glacier Blue */
    --btn-play: rgba(100, 180, 220, 0.95);
    --btn-play-secondary: rgba(90, 170, 210, 0.95);
    --btn-play-hover: rgba(120, 200, 235, 0.98);
    --btn-play-hover-secondary: rgba(110, 190, 225, 0.98);
    --btn-play-active: rgba(80, 160, 200, 0.95);
    --btn-play-active-secondary: rgba(70, 150, 190, 0.95);
    
    /* Button Colors - Expand - Deep Ice */
    --btn-expand: rgba(70, 140, 180, 0.95);
    --btn-expand-secondary: rgba(60, 130, 170, 0.95);
    --btn-expand-hover: rgba(90, 160, 200, 0.98);
    --btn-expand-hover-secondary: rgba(80, 150, 190, 0.98);
    --btn-expand-active: rgba(50, 120, 160, 0.95);
    --btn-expand-active-secondary: rgba(45, 110, 150, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(180, 210, 225, 0.25);
    --progress-fill-start: rgba(100, 180, 220, 0.95);
    --progress-fill-end: rgba(70, 140, 180, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(100, 180, 220, 0.98);
    --handle-hover: rgba(120, 200, 235, 1.0);
    --handle-border: rgba(80, 160, 200, 0.5);
    --handle-shadow: rgba(100, 180, 220, 0.5);
    
    /* Text Colors - Dark blue on ice */
    --text-primary: rgba(30, 60, 80, 0.95);
    --text-secondary: rgba(50, 80, 100, 0.85);
    --text-tertiary: rgba(80, 110, 130, 0.75);
    --text-muted: rgba(110, 140, 160, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(140, 180, 200, 0.35);
    --border-button: rgba(130, 170, 190, 0.3);
    --border-button-hover: rgba(120, 160, 180, 0.45);
    --border-play: rgba(100, 180, 220, 0.4);
    --border-play-hover: rgba(120, 200, 235, 0.55);
    --border-expand: rgba(70, 140, 180, 0.4);
    --border-expand-hover: rgba(90, 160, 200, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.15);
    --shadow-button: rgba(0, 0, 0, 0.1);
    --shadow-play: rgba(80, 160, 200, 0.3);
    --shadow-play-hover: rgba(100, 180, 220, 0.5);
    --shadow-expand: rgba(60, 130, 170, 0.3);
    --shadow-expand-hover: rgba(80, 150, 190, 0.5);
    --shadow-focus: rgba(100, 180, 220, 0.5);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - glacier blue gradient */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(120, 200, 235, 0.98),
        rgba(80, 150, 190, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 10px rgba(100, 180, 220, 0.5);
}

```

## Nebula

<img width="678" height="374" alt="2026-02-18 11-19-35" src="https://github.com/user-attachments/assets/6590cec1-0228-4060-bcf4-38460b1c194c" />

```css


:root {
    /* Background Colors - Deep Space */
    --bg-primary: rgba(10, 15, 25, 0.75);
    --bg-secondary: rgba(15, 20, 30, 0.75);
    --bg-album-cover: rgba(20, 25, 35, 0.85);
    --bg-album-secondary: rgba(25, 30, 40, 0.85);
    
    /* Button Colors - Default (Prev/Next) - Deep Blue */
    --btn-default: rgba(60, 80, 120, 0.85);
    --btn-default-secondary: rgba(50, 70, 110, 0.85);
    --btn-default-hover: rgba(80, 100, 140, 0.92);
    --btn-default-hover-secondary: rgba(70, 90, 130, 0.92);
    
    /* Button Colors - Play/Pause - Bright Orange Star */
    --btn-play: rgba(255, 180, 80, 0.95);
    --btn-play-secondary: rgba(245, 160, 60, 0.95);
    --btn-play-hover: rgba(255, 200, 100, 0.98);
    --btn-play-hover-secondary: rgba(255, 190, 90, 0.98);
    --btn-play-active: rgba(235, 150, 50, 0.95);
    --btn-play-active-secondary: rgba(225, 140, 40, 0.95);
    
    /* Button Colors - Expand - Deep Teal Nebula */
    --btn-expand: rgba(50, 140, 160, 0.95);
    --btn-expand-secondary: rgba(40, 130, 150, 0.95);
    --btn-expand-hover: rgba(70, 160, 180, 0.98);
    --btn-expand-hover-secondary: rgba(60, 150, 170, 0.98);
    --btn-expand-active: rgba(30, 120, 140, 0.95);
    --btn-expand-active-secondary: rgba(25, 110, 130, 0.95);
    
    /* Progress Bar Colors */
    --progress-bg: rgba(40, 50, 70, 0.25);
    --progress-fill-start: rgba(255, 180, 80, 0.95);
    --progress-fill-end: rgba(50, 140, 160, 0.95);
    
    /* Slider Handle Colors */
    --handle-color: rgba(255, 180, 80, 0.98);
    --handle-hover: rgba(255, 200, 100, 1.0);
    --handle-border: rgba(235, 150, 50, 0.5);
    --handle-shadow: rgba(255, 180, 80, 0.7);
    
    /* Text Colors - Starlight on void */
    --text-primary: rgba(255, 240, 220, 0.95);
    --text-secondary: rgba(220, 210, 195, 0.85);
    --text-tertiary: rgba(180, 175, 165, 0.75);
    --text-muted: rgba(140, 140, 135, 0.65);
    
    /* Border Colors */
    --border-primary: rgba(70, 85, 115, 0.35);
    --border-button: rgba(80, 95, 125, 0.3);
    --border-button-hover: rgba(90, 105, 135, 0.45);
    --border-play: rgba(255, 180, 80, 0.4);
    --border-play-hover: rgba(255, 200, 100, 0.55);
    --border-expand: rgba(50, 140, 160, 0.4);
    --border-expand-hover: rgba(70, 160, 180, 0.55);
    
    /* Shadow Colors */
    --shadow-default: rgba(0, 0, 0, 0.6);
    --shadow-button: rgba(0, 0, 0, 0.5);
    --shadow-play: rgba(255, 180, 80, 0.6);
    --shadow-play-hover: rgba(255, 200, 100, 0.8);
    --shadow-expand: rgba(50, 140, 160, 0.5);
    --shadow-expand-hover: rgba(70, 160, 180, 0.7);
    --shadow-focus: rgba(255, 180, 80, 0.8);
    
    /* Spacing & Sizes */
    --border-radius-container: 100px;
    --border-radius-section: 20px;
    --border-radius-album: 16px;
    --border-radius-button: 50%;
    --border-radius-progress: 2px;
    
    --padding-container: 12px;
    --padding-section: 16px;
}

/* Visualizer bars - cosmic fire and ice */
.visualizer-bar {
    background: linear-gradient(180deg, 
        rgba(255, 200, 100, 0.98),
        rgba(255, 160, 70, 0.98),
        rgba(70, 160, 180, 0.98));
    border-radius: 0px;
    transition: all 0.05s ease-out;
    margin: 0px;
    min-width: 1px;
    min-height: 3px;
    box-shadow: 0 0 14px rgba(255, 180, 80, 0.7),
                0 0 8px rgba(50, 140, 160, 0.5);
}

```





For people feeling like making their own themes and wanting to share it to the world, make sure to follow the above formatting of themes, and I will make sure to merge them!

# Community Themes

Empty for now!

