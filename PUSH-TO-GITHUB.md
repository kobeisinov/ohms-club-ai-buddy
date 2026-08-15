# Pushing this to GitHub

This folder is already a git repository with its history committed. It just
needs a remote to push to.

## Option A — with the GitHub CLI (one command)

If you have `gh` installed and logged in (`gh auth login`):

```bash
cd ohms-club-ai-buddy
gh repo create ohms-club-ai-buddy --public --source=. --remote=origin --push
```

That creates the repo under your account and pushes `main` in one step.
Swap `--public` for `--private` if you'd rather share it by invite.

## Option B — through the website

1. Go to <https://github.com/new>
2. Name it **`ohms-club-ai-buddy`**
3. Leave *"Add a README"*, *"Add .gitignore"* and *"Choose a license"*
   **unticked** — this repo already has all three, and pre-adding them causes
   a merge conflict on your first push
4. Click **Create repository**
5. Then, in this folder:

```bash
cd ohms-club-ai-buddy
git remote add origin https://github.com/YOUR-USERNAME/ohms-club-ai-buddy.git
git push -u origin main
```

## Option C — an organisation account

If Ohm's Club has its own GitHub org, put it there instead so it outlives any
one person's account:

```bash
gh repo create ohms-club/ohms-club-ai-buddy --public --source=. --remote=origin --push
```

---

## Once it's up

**Give participants this in the invite:**

```bash
git clone https://github.com/YOUR-USERNAME/ohms-club-ai-buddy.git
cd ohms-club-ai-buddy
```

Then point them at `docs/00-START-HERE.md`.

**Worth doing before the workshop:**

- Add the repo topics `esp32`, `esp32-c3`, `oled`, `workshop`,
  `hardware`, `arduino` so it's findable
- Turn on **Issues** so participants can report problems during the session
- Ask everyone to **fork** rather than clone if you want their versions
  visible afterwards — a gallery of 20 different personalities from one
  starting point is the best advert for the next workshop

**A note on `.gitignore`:** the `.pio/` build folder is already excluded.
Don't commit it — it's hundreds of megabytes of compiler output and it's
regenerated automatically on every build.
