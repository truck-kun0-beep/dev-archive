/* 
  =============================================
  script.js — The JavaScript (Behaviour)
  =============================================
  JavaScript makes the page interactive and 
  adds dynamic effects like animations.

  This file does ONE main thing:
  → SCROLL REVEAL ANIMATION

  When you scroll down the page, sections
  fade in smoothly instead of just appearing.

  HOW IT WORKS:
  1. We select all elements with class "reveal"
  2. We use IntersectionObserver to "watch" them
  3. When one enters the screen, we add the 
     CSS class "visible" to it
  4. The CSS transition in style.css does 
     the actual fade-in animation
  =============================================
*/


/* =============================================
   SCROLL REVEAL ANIMATION
   =============================================

   IntersectionObserver is a browser tool that 
   tells you when an element is visible on screen.

   Think of it like a security camera — it 
   watches elements and fires a callback when 
   they come into view.
   ============================================= */

// Step 1: Select ALL elements that have class "reveal"
// querySelectorAll returns a list of matching elements
const reveals = document.querySelectorAll('.reveal');

// Step 2: Create the observer
// The callback runs every time a watched element 
// enters or leaves the viewport
const observer = new IntersectionObserver(

  // "entries" is the list of elements being observed
  (entries) => {

    entries.forEach((entry, index) => {

      // "isIntersecting" = true when the element 
      // is visible in the browser viewport
      if (entry.isIntersecting) {

        // We delay each item slightly based on its index.
        // This creates a staggered "cascade" effect where 
        // items in the same group appear one after another.
        // index * 80 means: 0ms, 80ms, 160ms, 240ms...
        setTimeout(() => {
          entry.target.classList.add('visible');
          // Adding "visible" triggers the CSS transition 
          // defined in style.css under .reveal.visible
        }, index * 80);

        // Stop watching this element once it has appeared.
        // No need to keep watching something we've already shown.
        observer.unobserve(entry.target);
      }

    });
  },

  // Options object — configure how the observer works
  {
    threshold: 0.1  // Trigger when 10% of the element is visible
                    // (0 = trigger immediately, 1 = fully visible)
  }
);

// Step 3: Tell the observer to watch each "reveal" element
reveals.forEach(element => {
  observer.observe(element);
});

/* 
  That's it! Now every element with class="reveal" 
  will fade in smoothly when you scroll to it.

  To make something reveal-on-scroll, just add 
  the class "reveal" to it in index.html, like:
    <div class="section-header reveal">...</div>
*/
