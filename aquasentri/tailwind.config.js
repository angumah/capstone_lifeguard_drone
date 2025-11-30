/** @type {import('tailwindcss').Config} */
export default {
  content: [
    "./index.html",
    "./src/**/*.{js,ts,jsx,tsx}",
  ],

  // Tailwind v4 encourages design tokens
  theme: {
    extend: {}, 
  },

  // plugins still work normally
  plugins: [],
};
