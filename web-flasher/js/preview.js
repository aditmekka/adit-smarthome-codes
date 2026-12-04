// preview.js - draws a demo's parts and plays its scripted scenario.
// frameAt() and createPlayer() do not touch the DOM, so they run in Node for
// tests. Stage builds the drawn board and only runs in a browser.

// Same thresholds as demo_rain.cpp, so the preview labels match the firmware.
const RAIN_WET_PERCENT = 55;
const RAIN_DRY_PERCENT = 20;

const LCD_COLUMNS = 16;

function defaultFrame() {
  return {
    lcd: ['', ''],
    leds: { color: '#ffffff', level: 0 },
    door: { angle: 95, label: 'CLOSED' },
    clothes: { angle: 82, label: 'OUT' },
    pir: false,
    events: 0,
    dht: { t: null, h: null },
    light: 0,
    wet: 0,
    tag: { uid: null, status: null },
    ip: '',
    buzzer: false,
  };
}

// The state at time t: every step at or before t, merged in order. Object
// values merge key by key; `beep` opens a buzzer window instead of being stored.
export function frameAt(scenario, t) {
  const frame = defaultFrame();
  const beeps = [];

  for (const step of scenario.steps) {
    if (step.at > t) {
      break;
    }
    for (const [key, value] of Object.entries(step)) {
      if (key === 'at') {
        continue;
      }
      if (key === 'beep') {
        beeps.push([step.at, step.at + value]);
      } else if (value !== null && typeof value === 'object' && !Array.isArray(value)) {
        frame[key] = { ...frame[key], ...value };
      } else {
        frame[key] = value;
      }
    }
  }

  frame.buzzer = beeps.some(([from, to]) => t >= from && t < to);
  return frame;
}

// Plays a scenario on a loop. render(frame, t) is called on every animation
// frame, and seek() jumps the timeline while it runs.
export function createPlayer(scenario, render) {
  let t = 0;
  let speed = 1;
  let playing = true;
  let last = null;
  let raf = 0;

  function show() {
    render(frameAt(scenario, t), t);
  }

  function tick(now) {
    if (last !== null && playing) {
      t = (t + (now - last) * speed) % scenario.duration;
    }
    last = now;
    show();
    raf = requestAnimationFrame(tick);
  }

  return {
    start() {
      last = null;
      raf = requestAnimationFrame(tick);
    },
    stop() {
      cancelAnimationFrame(raf);
    },
    toggle() {
      playing = !playing;
      return playing;
    },
    restart() {
      t = 0;
      playing = true;
      show();
    },
    seek(ms) {
      t = Math.max(0, Math.min(ms, scenario.duration - 1));
      show();
    },
    setSpeed(value) {
      speed = value;
    },
    get time() {
      return t;
    },
    get playing() {
      return playing;
    },
  };
}

function el(tag, className, text) {
  const node = document.createElement(tag);
  if (className) {
    node.className = className;
  }
  if (text !== undefined) {
    node.textContent = text;
  }
  return node;
}

function pad(text) {
  return (text ?? '').padEnd(LCD_COLUMNS, ' ').slice(0, LCD_COLUMNS);
}

// Each part builds its own element and returns { node, update(frame) }.
const PARTS = {
  lcd() {
    const node = el('div', 'lcd');
    const rows = [el('div', 'lcd-row'), el('div', 'lcd-row')];
    node.append(...rows);
    return {
      node,
      update(frame) {
        // Only a changed row flips, so the animation plays once per new text.
        [pad(frame.lcd[0]), pad(frame.lcd[1])].forEach((text, i) => {
          const row = rows[i];
          if (row.textContent === text) {
            return;
          }
          row.textContent = text;
          row.classList.remove('flip');
          void row.offsetWidth;
          row.classList.add('flip');
        });
      },
    };
  },

  dht() {
    const node = el('div', 'readings');
    const temp = el('div', 'reading');
    const hum = el('div', 'reading');
    const tempValue = el('span', 'reading-value');
    const humValue = el('span', 'reading-value');
    temp.append(tempValue, el('span', 'reading-unit', '°C'));
    hum.append(humValue, el('span', 'reading-unit', '%'));
    node.append(temp, hum);
    return {
      node,
      update(frame) {
        tempValue.textContent = frame.dht.t === null ? '--' : String(frame.dht.t);
        humValue.textContent = frame.dht.h === null ? '--' : String(frame.dht.h);
      },
    };
  },

  light() {
    const node = el('div', 'meter');
    const fill = el('div', 'meter-fill');
    const value = el('div', 'meter-value');
    node.append(el('div', 'meter-track'), value);
    node.querySelector('.meter-track').append(fill);
    return {
      node,
      update(frame) {
        fill.style.width = `${frame.light}%`;
        value.textContent = `${frame.light}%`;
      },
    };
  },

  rain() {
    const node = el('div', 'meter');
    const fill = el('div', 'meter-fill rain');
    const value = el('div', 'meter-value');
    node.append(el('div', 'meter-track'), value);
    node.querySelector('.meter-track').append(fill);
    return {
      node,
      update(frame) {
        const wet = frame.wet;
        const label = wet >= RAIN_WET_PERCENT ? 'WET' : wet <= RAIN_DRY_PERCENT ? 'DRY' : 'DAMP';
        fill.style.width = `${wet}%`;
        value.textContent = `${label} ${wet}%`;
      },
    };
  },

  leds() {
    const node = el('div', 'strip');
    const count = this.count ?? 4;
    // The LEDs are wired as a square matrix, so lay them out in rows of sqrt(count).
    node.classList.add('matrix');
    node.style.setProperty('--cols', String(Math.ceil(Math.sqrt(count))));
    const dots = [];
    for (let i = 0; i < count; i++) {
      const dot = el('span', 'led');
      dot.style.setProperty('--i', String(i));
      dots.push(dot);
      node.append(dot);
    }
    return {
      node,
      update(frame) {
        const { color, level } = frame.leds;
        for (const dot of dots) {
          if (level <= 0) {
            dot.style.background = '#3b3b3b';
            dot.style.boxShadow = 'none';
          } else {
            dot.style.background = color;
            dot.style.boxShadow = `0 0 ${Math.round(level * 40)}px ${Math.round(level * 14)}px ${color}`;
          }
        }
      },
    };
  },

  tag() {
    const node = el('div', 'tag');
    const uid = el('div', 'tag-uid', '--');
    node.append(el('div', 'tag-label', 'UID'), uid);
    return {
      node,
      update(frame) {
        node.classList.toggle('ok', frame.tag.status === 'ok');
        node.classList.toggle('deny', frame.tag.status === 'deny');
        uid.textContent = frame.tag.uid ?? '--';
      },
    };
  },

  door() {
    return slidingDoor();
  },

  clothes() {
    return servo();
  },

  pir() {
    const node = el('div', 'pir');
    const cone = el('div', 'pir-cone');
    const dome = el('div', 'pir-dome');
    const events = el('div', 'pir-events');
    node.append(cone, dome, events);
    return {
      node,
      update(frame) {
        node.classList.toggle('on', frame.pir);
        events.textContent = `${frame.events}`;
      },
    };
  },

  buzzer() {
    const node = el('div', 'buzzer');
    node.append(el('span', 'ripple r1'), el('span', 'ripple r2'), el('span', 'buzzer-core'));
    return {
      node,
      update(frame) {
        node.classList.toggle('on', frame.buzzer);
      },
    };
  },
};

// A servo arm. The firmware angle 0..180 maps to the arm sweep: 90 points up.
function servo() {
  const node = el('div', 'servo');
  const arm = el('div', 'servo-arm');
  const label = el('div', 'servo-label');
  node.append(arm, label);
  return {
    node,
    update(frame, which) {
      const state = frame[which];
      arm.style.transform = `rotate(${state.angle - 90}deg)`;
      label.textContent = `${state.angle}° ${state.label}`;
    },
  };
}

// The door is a sliding panel moved by a scotch yoke. The servo turns a crank
// pin; the pin's sideways travel is cos(angle), so the yoke moves as a cosine of
// the servo angle. Normalised between the closed and open stops, that gives the
// panel position.
const DOOR_CLOSED_DEG = 95;
const DOOR_OPEN_DEG = 170;
// The panel is as wide as the doorway, so at full travel it is clipped off the
// frame and the doorway is clear.
const DOOR_TRAVEL_PX = 124;

function yokeFraction(angle) {
  const rad = (deg) => (deg * Math.PI) / 180;
  const span = Math.cos(rad(DOOR_CLOSED_DEG)) - Math.cos(rad(DOOR_OPEN_DEG));
  const fraction = (Math.cos(rad(DOOR_CLOSED_DEG)) - Math.cos(rad(angle))) / span;
  return Math.min(1, Math.max(0, fraction));
}

function slidingDoor() {
  const node = el('div', 'door');
  const opening = el('div', 'door-opening');
  const panel = el('div', 'door-panel');
  const label = el('div', 'servo-label');
  node.append(opening, panel, label);
  return {
    node,
    update(frame, which) {
      const state = frame[which];
      panel.style.transform = `translateX(${(yokeFraction(state.angle) * DOOR_TRAVEL_PX).toFixed(1)}px)`;
      label.textContent = `${state.angle}° ${state.label}`;
    },
  };
}

// Builds the drawn board for one demo. labelFor(part) gives the caption text.
export class Stage {
  constructor(root, demo, labelFor) {
    this.root = root;
    this.parts = [];
    root.replaceChildren();

    demo.parts.forEach((name, index) => {
      const build = PARTS[name];
      const context = { count: demo.leds };
      const part = build.call(context);
      const isServo = name === 'door' || name === 'clothes';
      const card = el('div', `part part-${name}`);
      card.style.setProperty('--i', String(index));
      card.append(el('div', 'part-caption', labelFor(name)), part.node);
      root.append(card);
      this.parts.push({ name, update: part.update, isServo });
    });
  }

  render(frame) {
    for (const part of this.parts) {
      if (part.isServo) {
        part.update(frame, part.name);
      } else {
        part.update(frame);
      }
    }
  }
}
