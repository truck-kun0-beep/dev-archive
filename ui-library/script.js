/* ============================================================
   BLOCKS UI Library — script.js
   ============================================================ */

/* ── DARK / LIGHT THEME ─────────────────────────── */
const themeBtn   = document.getElementById('themeBtn');
const themeLabel = document.getElementById('themeLabel');
const html       = document.documentElement;

function setTheme(t) {
  html.setAttribute('data-theme', t);
  localStorage.setItem('bl-theme', t);
  themeLabel.textContent = t === 'dark' ? 'Light' : 'Dark';
}

themeBtn.addEventListener('click', () => {
  setTheme(html.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
});

// Load saved theme
const saved = localStorage.getItem('bl-theme') || 'dark';
setTheme(saved);


/* ── SIDEBAR TOGGLE (mobile) ────────────────────── */
const sidebar       = document.getElementById('sidebar');
const sidebarToggle = document.getElementById('sidebarToggle');

sidebarToggle.addEventListener('click', () => {
  sidebar.classList.toggle('open');
});

// Close sidebar when a link is clicked on mobile
document.querySelectorAll('.slink').forEach(link => {
  link.addEventListener('click', () => {
    if (window.innerWidth <= 900) {
      sidebar.classList.remove('open');
    }
  });
});


/* ── ACTIVE SIDEBAR LINK ON SCROLL ─────────────── */
const sections = document.querySelectorAll('.comp-section');
const slinks   = document.querySelectorAll('.slink');

const observer = new IntersectionObserver((entries) => {
  entries.forEach(entry => {
    if (entry.isIntersecting) {
      slinks.forEach(l => l.classList.remove('active'));
      const active = document.querySelector(`.slink[href="#${entry.target.id}"]`);
      if (active) active.classList.add('active');
    }
  });
}, { rootMargin: '-30% 0px -60% 0px' });

sections.forEach(s => observer.observe(s));


/* ── COPY CODE BUTTON ───────────────────────────── */
function copyCode(btn) {
  const code = btn.nextElementSibling.querySelector('code');
  navigator.clipboard.writeText(code.innerText).then(() => {
    btn.innerHTML = '<i class="fas fa-check"></i>';
    btn.classList.add('copied');
    setTimeout(() => {
      btn.innerHTML = '<i class="fas fa-copy"></i>';
      btn.classList.remove('copied');
    }, 1800);
  });
}


/* ── MODALS ─────────────────────────────────────── */
function openModal(id) {
  document.getElementById(id).classList.add('open');
  document.body.style.overflow = 'hidden';
}

function closeModal(id) {
  document.getElementById(id).classList.remove('open');
  document.body.style.overflow = '';
}

function overlayClose(e, id) {
  if (e.target === document.getElementById(id)) closeModal(id);
}

// Close modals with Escape key
document.addEventListener('keydown', e => {
  if (e.key === 'Escape') {
    document.querySelectorAll('.bl-modal-overlay.open').forEach(m => {
      closeModal(m.id);
    });
  }
});


/* ── TOASTS ─────────────────────────────────────── */
const toastConfig = {
  success: { icon: 'fa-circle-check',     text: 'Saved successfully!' },
  error:   { icon: 'fa-circle-xmark',     text: 'Something went wrong.' },
  info:    { icon: 'fa-circle-info',       text: 'Here is some information.' },
  warning: { icon: 'fa-triangle-exclamation', text: 'Please check this warning.' },
};

function showToast(type) {
  const container = document.getElementById('toastContainer');
  const cfg = toastConfig[type];

  const toast = document.createElement('div');
  toast.className = `bl-toast bl-toast-${type}`;
  toast.innerHTML = `
    <i class="fas ${cfg.icon}"></i>
    <span>${cfg.text}</span>
    <button class="toast-close" onclick="removeToast(this.parentElement)">
      <i class="fas fa-xmark"></i>
    </button>
  `;

  container.appendChild(toast);

  // Auto remove after 3.5 seconds
  setTimeout(() => removeToast(toast), 3500);
}

function removeToast(toast) {
  if (!toast || !toast.parentElement) return;
  toast.classList.add('hide');
  setTimeout(() => toast.remove(), 300);
}


/* ── TABS ───────────────────────────────────────── */
function switchTab(btn, panelId) {
  // Update tab buttons
  const tabList = btn.parentElement;
  tabList.querySelectorAll('.bl-tab').forEach(t => t.classList.remove('active'));
  btn.classList.add('active');

  // Update panels
  const panels = btn.closest('.bl-tabs').querySelectorAll('.bl-tab-panel');
  panels.forEach(p => p.classList.remove('active'));
  document.getElementById(panelId).classList.add('active');
}
