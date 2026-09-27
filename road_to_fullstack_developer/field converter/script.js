const categories = [
    { name: "Length", a: "meters", b: "feet", toB: v => v * 3.28084, toA: v => v * 0.3048 },
    { name: "Volume", a: "liters", b: "gallons", toB: v => v * 0.264172, toA: v => v * 3.78541 },
    { name: "Mass", a: "kilograms", b: "pounds", toB: v => v * 2.20462, toA: v => v * 0.453592 },
    { name: "Temperature", a: "celsius", b: "fahrenheit", toB: v => v * 9/5 + 32, toA: v => (v - 32) * 5/9 },
    { name: "Speed", a: "km/h", b: "mph", toB: v => v * 0.621371, toA: v => v * 1.60934 },
    { name: "Area", a: "sq. meters", b: "sq. feet", toB: v => v * 10.7639, toA: v => v * 0.092903 },
    { name: "Digital storage", a: "megabytes", b: "gigabytes", toB: v => v / 1024, toA: v => v * 1024 },
  ];

  function truncate3(n){
    const neg = n < 0;
    const t = Math.floor(Math.abs(n) * 1000) / 1000;
    return (neg ? -t : t).toFixed(3);
  }

  function render(value){
    const container = document.getElementById('results');
    container.innerHTML = '';
    categories.forEach(cat => {
      const card = document.createElement('div');
      card.className = 'card';
      const aToB = truncate3(cat.toB(value));
      const bToA = truncate3(cat.toA(value));
      card.innerHTML = `
        <div class="cat"><span class="swatch"></span>${cat.name}</div>
        <div class="row"><b>${value}</b> ${cat.a} = <span class="num">${aToB}</span> ${cat.b}</div>
        <hr>
        <div class="row"><b>${value}</b> ${cat.b} = <span class="num">${bToA}</span> ${cat.a}</div>
      `;
      container.appendChild(card);
    });
  }

  const input = document.getElementById('value');
  document.getElementById('convert').addEventListener('click', () => {
    const v = parseFloat(input.value);
    render(isNaN(v) ? 0 : v);
  });
  input.addEventListener('keydown', e => {
    if(e.key === 'Enter') document.getElementById('convert').click();
  });

  render(parseFloat(input.value));