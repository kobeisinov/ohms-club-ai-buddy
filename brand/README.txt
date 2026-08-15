OHM'S CLUB — LOGO KIT (web-ready)
=================================

COLORS
  Ohm Blue  #6F9CCB   — primary, use on light/paper backgrounds
  Cream     #FAF8F1   — reverse, use on blue or dark backgrounds
  Ink       #1A1A17   — single-color / mono contexts
  Paper     #FAF9F5   — the default surface color

FOLDERS
  svg/       Scalable vector — USE THESE on the web whenever possible.
             ohms-icon-{blue,cream,ink}.svg       the Ω's mark
             ohms-wordmark-{blue,cream,ink}.svg   the "Ohm's Club" wordmark
  png/       Transparent raster fallback (when SVG can't be used).
             icon: 1024 / 512 / 256 px   ·   wordmark: 1600 / 800 px
  favicon/   Browser tab + installable-app icons (see snippet below).
  social/    Square avatars for Discord / X / IG (512 px, filled).
             avatar-blue-512.png   cream mark on blue
             avatar-paper-512.png  blue mark on paper

WHEN TO USE WHICH
  • Website header / docs:   svg wordmark (blue on light, cream on dark)
  • App / Discord / profile: social/avatar-*.png or favicon/icon-512.png
  • Browser tab:             favicon set below
  • Tight spaces / stamps:   the icon (Ω's), never below 24 px

HTML — paste into <head>
  <link rel="icon" type="image/svg+xml" href="/favicon.svg">
  <link rel="icon" href="/favicon.ico" sizes="any">
  <link rel="icon" type="image/png" sizes="32x32" href="/favicon-32x32.png">
  <link rel="icon" type="image/png" sizes="16x16" href="/favicon-16x16.png">
  <link rel="apple-touch-icon" sizes="180x180" href="/apple-touch-icon.png">
  <link rel="manifest" href="/site.webmanifest">

  (Upload the favicon/ files + site.webmanifest to your site root, or
   adjust the paths above to wherever you host them.)

USAGE EXAMPLES
  <img src="/ohms-wordmark-blue.svg" alt="Ohm's Club" width="200">
  <img src="/ohms-icon-cream.svg" alt="Ohm's Club" width="40">   <!-- on a blue bg -->

CLEAR SPACE & DON'TS
  Keep clear space of at least one Ω-height around the logo.
  Don't recolor outside the palette, stretch, rotate, add shadows,
  place on busy/low-contrast backgrounds, or re-set it in another font.

made with solder & coffee.
