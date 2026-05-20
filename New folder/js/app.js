/* ============================================================
   VELVET UI — app.js
   All interactive features for the documentation site
   ============================================================ */

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   1. THEME (DARK / LIGHT)
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
const html      = document.documentElement;
const themeBtn  = document.getElementById('themeBtn');
const themeIcon = document.getElementById('themeIcon');

function setTheme(t) {
  html.setAttribute('data-theme', t);
  localStorage.setItem('velvet-theme', t);
  themeIcon.className = t === 'dark' ? 'fas fa-sun' : 'fas fa-moon';
}

themeBtn.addEventListener('click', () => {
  setTheme(html.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
});

setTheme(localStorage.getItem('velvet-theme') || 'light');


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   2. SIDEBAR NAVIGATION
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
const navItems  = document.querySelectorAll('.nav-item[data-section]');
const sections  = document.querySelectorAll('.content-section');
const sidebar   = document.getElementById('sidebar');
const overlay   = document.getElementById('sidebarOverlay');
const openBtn   = document.getElementById('sidebarOpenBtn');

// Switch section
function showSection(id) {
  sections.forEach(s  => s.classList.remove('active'));
  navItems.forEach(n  => n.classList.remove('active'));

  const target = document.getElementById(id);
  const navBtn = document.querySelector(`.nav-item[data-section="${id}"]`);

  if (target) target.classList.add('active');
  if (navBtn) navBtn.classList.add('active');

  // Scroll to top of content
  document.querySelector('.main-content').scrollTo({ top: 0, behavior: 'smooth' });

  // Close sidebar on mobile
  if (window.innerWidth <= 768) closeSidebar();
}

navItems.forEach(item => {
  item.addEventListener('click', () => showSection(item.dataset.section));
});

// Mobile sidebar open/close
function openSidebar()  { sidebar.classList.add('open'); overlay.classList.add('open'); }
function closeSidebar() { sidebar.classList.remove('open'); overlay.classList.remove('open'); }

openBtn.addEventListener('click', openSidebar);
overlay.addEventListener('click', closeSidebar);


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   3. SEARCH
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
const searchInput   = document.getElementById('searchInput');
const searchResults = document.getElementById('searchResults');

// All searchable items
const searchIndex = [
  { label:'Buttons',      icon:'fa-hand-pointer',  section:'sec-buttons'  },
  { label:'Primary Button',icon:'fa-hand-pointer', section:'sec-buttons'  },
  { label:'Outline Button',icon:'fa-hand-pointer', section:'sec-buttons'  },
  { label:'Button Sizes',  icon:'fa-hand-pointer', section:'sec-buttons'  },
  { label:'Button Groups', icon:'fa-hand-pointer', section:'sec-buttons'  },
  { label:'Cards',         icon:'fa-square',        section:'sec-cards'    },
  { label:'Profile Card',  icon:'fa-user',          section:'sec-cards'    },
  { label:'Pricing Card',  icon:'fa-tag',           section:'sec-cards'    },
  { label:'Forms',         icon:'fa-pen-to-square', section:'sec-forms'    },
  { label:'Text Input',    icon:'fa-keyboard',      section:'sec-forms'    },
  { label:'Checkbox',      icon:'fa-check-square',  section:'sec-forms'    },
  { label:'Toggle Switch', icon:'fa-toggle-on',     section:'sec-forms'    },
  { label:'Alerts',        icon:'fa-bell',          section:'sec-alerts'   },
  { label:'Success Alert', icon:'fa-circle-check',  section:'sec-alerts'   },
  { label:'Modals',        icon:'fa-window-maximize',section:'sec-modals'  },
  { label:'Confirm Dialog',icon:'fa-triangle-exclamation',section:'sec-modals'},
  { label:'Navigation',    icon:'fa-compass',       section:'sec-nav'      },
  { label:'Breadcrumb',    icon:'fa-ellipsis',      section:'sec-nav'      },
  { label:'Tabs',          icon:'fa-table-columns', section:'sec-nav'      },
  { label:'Pagination',    icon:'fa-ellipsis',      section:'sec-nav'      },
  { label:'Tables',        icon:'fa-table',         section:'sec-tables'   },
  { label:'Striped Table', icon:'fa-table',         section:'sec-tables'   },
  { label:'Getting Started',icon:'fa-rocket',       section:'sec-home'     },
  { label:'Color Palette', icon:'fa-palette',       section:'sec-palette'  },
];

searchInput.addEventListener('input', () => {
  const q = searchInput.value.trim().toLowerCase();
  if (!q) { searchResults.classList.remove('visible'); return; }

  const hits = searchIndex.filter(item => item.label.toLowerCase().includes(q));
  searchResults.classList.add('visible');
  searchResults.innerHTML = hits.length
    ? hits.map(h => `
        <div class="search-result-item" onclick="showSection('${h.section}');clearSearch()">
          <i class="fas ${h.icon}"></i>${h.label}
        </div>`).join('')
    : `<div class="no-results"><i class="fas fa-magnifying-glass"></i> No results for "${q}"</div>`;
});

function clearSearch() {
  searchInput.value = '';
  searchResults.classList.remove('visible');
}

document.addEventListener('click', e => {
  if (!searchInput.contains(e.target) && !searchResults.contains(e.target)) {
    searchResults.classList.remove('visible');
  }
});

searchInput.addEventListener('keydown', e => {
  if (e.key === 'Escape') clearSearch();
});


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   4. COPY CODE BUTTON
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
function copyCode(btn) {
  const pre  = btn.closest('.comp-code').querySelector('pre');
  const text = pre.innerText;

  navigator.clipboard.writeText(text).then(() => {
    btn.innerHTML = '<i class="fas fa-check"></i> Copied!';
    btn.classList.add('copied');
    setTimeout(() => {
      btn.innerHTML = '<i class="fas fa-copy"></i> Copy';
      btn.classList.remove('copied');
    }, 2000);
  });
}

// Copy any arbitrary code block
function copyBlock(btn) {
  const code = btn.closest('.starter-block, .sc-codebox').querySelector('pre');
  navigator.clipboard.writeText(code.innerText).then(() => {
    const old = btn.innerHTML;
    btn.innerHTML = '<i class="fas fa-check"></i> Copied!';
    btn.style.color = '#22c55e';
    setTimeout(() => {
      btn.innerHTML = old;
      btn.style.color = '';
    }, 2000);
  });
}


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   5. FILTER CHIPS
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
document.querySelectorAll('.filter-bar').forEach(bar => {
  bar.querySelectorAll('.filter-chip').forEach(chip => {
    chip.addEventListener('click', () => {
      bar.querySelectorAll('.filter-chip').forEach(c => c.classList.remove('active'));
      chip.classList.add('active');

      const filter = chip.dataset.filter;
      const parent = chip.closest('.content-section');

      parent.querySelectorAll('.comp-block[data-tag]').forEach(block => {
        if (filter === 'all' || block.dataset.tag.split(' ').includes(filter)) {
          block.style.display = '';
        } else {
          block.style.display = 'none';
        }
      });
    });
  });
});


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   6. MODALS
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
function openModal(id)  {
  const m = document.getElementById(id);
  if (m) { m.classList.add('open'); document.body.style.overflow = 'hidden'; }
}
function closeModal(id) {
  const m = document.getElementById(id);
  if (m) { m.classList.remove('open'); document.body.style.overflow = ''; }
}

// Close on overlay click
document.querySelectorAll('.modal-overlay').forEach(overlay => {
  overlay.addEventListener('click', e => {
    if (e.target === overlay) closeModal(overlay.id);
  });
});

// Close on Escape
document.addEventListener('keydown', e => {
  if (e.key === 'Escape') {
    document.querySelectorAll('.modal-overlay.open')
            .forEach(m => closeModal(m.id));
  }
});


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   7. TOAST NOTIFICATIONS
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
const toastContainer = document.getElementById('toastContainer');

const toastIcons = {
  success: 'fa-circle-check',
  error:   'fa-circle-xmark',
  warning: 'fa-triangle-exclamation',
  info:    'fa-circle-info',
};
const toastTitles = {
  success: 'Success!',
  error:   'Error',
  warning: 'Warning',
  info:    'Info',
};

function showToast(type, message, duration = 3500) {
  const toast = document.createElement('div');
  toast.className = `toast toast-${type}`;
  toast.innerHTML = `
    <i class="fas ${toastIcons[type]} toast-icon"></i>
    <div class="toast-body">
      <div class="toast-title">${toastTitles[type]}</div>
      <div class="toast-msg">${message}</div>
    </div>
    <button class="toast-close-btn" onclick="dismissToast(this.closest('.toast'))">
      <i class="fas fa-xmark"></i>
    </button>
  `;
  toastContainer.appendChild(toast);
  setTimeout(() => dismissToast(toast), duration);
}

function dismissToast(toast) {
  if (!toast || !toast.parentElement) return;
  toast.classList.add('hiding');
  setTimeout(() => toast.remove(), 300);
}


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   8. TABS
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
function switchTab(btn, panelId) {
  const tabGroup = btn.closest('.tabs');
  const panelGroup = btn.closest('.tab-component').querySelector('.tab-panels');

  tabGroup.querySelectorAll('.tab-btn').forEach(t => t.classList.remove('active'));
  panelGroup.querySelectorAll('.tab-panel').forEach(p => p.classList.remove('active'));

  btn.classList.add('active');
  document.getElementById(panelId).classList.add('active');
}


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   9. AI COLOR PALETTE GENERATOR
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */

// Convert hex → HSL
function hexToHsl(hex) {
  let r = parseInt(hex.slice(1,3),16)/255;
  let g = parseInt(hex.slice(3,5),16)/255;
  let b = parseInt(hex.slice(5,7),16)/255;
  const max = Math.max(r,g,b), min = Math.min(r,g,b);
  let h,s,l = (max+min)/2;
  if (max===min) { h=s=0; }
  else {
    const d = max-min;
    s = l>.5 ? d/(2-max-min) : d/(max+min);
    switch(max) {
      case r: h=((g-b)/d+(g<b?6:0))/6; break;
      case g: h=((b-r)/d+2)/6; break;
      case b: h=((r-g)/d+4)/6; break;
    }
  }
  return [Math.round(h*360), Math.round(s*100), Math.round(l*100)];
}

// HSL → hex
function hslToHex(h,s,l) {
  s/=100; l/=100;
  const k = n => (n+h/30)%12;
  const a = s*Math.min(l,1-l);
  const f = n => l-a*Math.max(-1,Math.min(k(n)-3,Math.min(9-k(n),1)));
  return '#' + [f(0),f(8),f(4)].map(x =>
    Math.round(x*255).toString(16).padStart(2,'0')
  ).join('');
}

// Generate palette based on mode
function generatePalette(baseHex, mode) {
  const [h,s,l] = hexToHsl(baseHex);
  const shades = [95,85,70,55,45,35,25,15];

  switch(mode) {
    case 'monochromatic':
      return shades.map(li => hslToHex(h, s, li));
    case 'complementary':
      return [
        ...shades.slice(0,4).map(li => hslToHex(h, s, li)),
        ...shades.slice(0,4).map(li => hslToHex((h+180)%360, s, li)),
      ];
    case 'triadic':
      return [
        hslToHex(h,s,l), hslToHex(h,s,Math.max(l-20,10)),
        hslToHex((h+120)%360,s,l), hslToHex((h+120)%360,s,Math.max(l-20,10)),
        hslToHex((h+240)%360,s,l), hslToHex((h+240)%360,s,Math.max(l-20,10)),
        hslToHex(h,s,90), hslToHex(h,s,15),
      ];
    case 'analogous':
      return [
        hslToHex((h-30+360)%360,s,l+15),
        hslToHex((h-20+360)%360,s,l+5),
        hslToHex(h,s,l),
        hslToHex((h+20)%360,s,l-10),
        hslToHex((h+30)%360,s,l-20),
        hslToHex(h,s,90), hslToHex(h,s,50), hslToHex(h,s,15),
      ];
    default:
      return shades.map(li => hslToHex(h, s, li));
  }
}

// Render swatches
function renderPalette() {
  const baseColor  = document.getElementById('paletteColor').value;
  const mode       = document.getElementById('paletteMode').value;
  const colors     = generatePalette(baseColor, mode);
  const container  = document.getElementById('paletteSwatches');

  container.innerHTML = colors.map((hex, i) => `
    <div class="palette-swatch" onclick="copyHex('${hex}',this)"
         title="Click to copy ${hex}">
      <div class="swatch-color" style="background:${hex}"></div>
      <div class="swatch-label">${hex}</div>
    </div>
  `).join('');
}

function copyHex(hex, el) {
  navigator.clipboard.writeText(hex).then(() => {
    const label = el.querySelector('.swatch-label');
    const orig  = label.textContent;
    label.textContent = 'Copied!';
    setTimeout(() => label.textContent = orig, 1200);
  });
}

function exportCSS() {
  const baseColor = document.getElementById('paletteColor').value;
  const mode      = document.getElementById('paletteMode').value;
  const colors    = generatePalette(baseColor, mode);
  const css = `:root {\n${colors.map((c,i) => `  --color-${i+1}: ${c};`).join('\n')}\n}`;
  navigator.clipboard.writeText(css).then(() =>
    showToast('success', 'CSS variables copied to clipboard!')
  );
}

// Init palette on load
document.addEventListener('DOMContentLoaded', () => {
  renderPalette();
  document.getElementById('paletteColor').addEventListener('input', renderPalette);
  document.getElementById('paletteMode').addEventListener('change', renderPalette);
});


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   10. SCROLL TO TOP BUTTON
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
const mainContent = document.querySelector('.main-content');
const scrollTopBtn = document.getElementById('scrollTop');

mainContent.addEventListener('scroll', () => {
  scrollTopBtn.classList.toggle('visible', mainContent.scrollTop > 300);
});

scrollTopBtn.addEventListener('click', () => {
  mainContent.scrollTo({ top:0, behavior:'smooth' });
});


/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   11. CODE TAB SWITCHER (in comp blocks)
   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
document.querySelectorAll('.code-tabs').forEach(tabsEl => {
  tabsEl.querySelectorAll('.code-tab').forEach(tab => {
    tab.addEventListener('click', () => {
      const block = tab.closest('.comp-block');
      tabsEl.querySelectorAll('.code-tab').forEach(t => t.classList.remove('active'));
      tab.classList.add('active');
      // (In a multi-language setup you'd swap code content here)
    });
  });
});
