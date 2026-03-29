# 🗂️ Portfolio — File Guide for Beginners

Welcome! Here's a quick guide to understand your portfolio project.

---

## 📁 Your Files

```
portfolio/
│
├── index.html   ← The structure (content, text, links)
├── style.css    ← The styling (colours, fonts, layout)
└── script.js    ← The behaviour (scroll animations)
```

---

## 🚀 How to Open Your Portfolio

1. Open your file manager and find the `portfolio` folder
2. Double-click `index.html`
3. It will open in your browser — that's your portfolio!

---

## ✏️ How to Edit Your Information

### Change Your Name
Open `index.html` and find:
```html
<a class="nav-logo" href="#">Alex.</a>
<h1 class="hero-name">Alex<br><em>Johnson</em></h1>
```
Replace `Alex` and `Johnson` with your own name.

### Change Your Bio
Find the paragraph with class `hero-bio` and replace the text inside it.

### Change Your Projects
Find each `<div class="project-card">` block and update:
- `project-title` → Your project name
- `project-desc` → What the project does
- `<span class="tag">` → The technologies you used

### Change Contact Links
Find the `<a href="mailto:...">` links and replace:
- `alex@example.com` with your email
- GitHub and LinkedIn URLs with your own profile links

### Change the Stats (About section)
Find `<div class="stat-num">` and update the numbers.

---

## 🎨 How to Change Colours

Open `style.css` and find the `:root` section at the top:
```css
:root {
  --bg:        #F5F2ED;  ← Background colour
  --ink:       #1A1814;  ← Main text colour
  --accent:    #C94A2A;  ← Highlight / red colour
  ...
}
```
Change the hex colour codes to any colour you like.
You can pick colours at: https://coolors.co

---

## 💡 Tips for Beginners

- **HTML comments** look like this: `<!-- this is a comment -->`
- **CSS comments** look like this: `/* this is a comment */`
- **JS comments** look like this: `// this is a comment`
- Comments are ignored by the browser — they're just notes for YOU
- If something breaks, press `Ctrl+Z` to undo

---

## 📚 Learn More

- HTML basics: https://www.w3schools.com/html/
- CSS basics: https://www.w3schools.com/css/
- JavaScript basics: https://www.w3schools.com/js/
