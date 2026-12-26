"use strict";
const byId = (id) => document.getElementById(id);
const held = new Map();
const keys = new Map([
  ["ArrowLeft", 16],
  ["ArrowRight", 32],
]);
const buttons = [];
const groups = ["Đầu trước", "Đầu sau", "Cả hai"];
const codes = ["FL", "FR", "RL", "RR", "BL", "BR"];
const letters = "QWASZX";
const names = ["Trái", "Phải"];

for (const [row, title] of groups.entries()) {
  const group = document.createElement("section");
  group.className = "group";
  group.innerHTML =
    '<div class="group-heading"><h2>' +
    title +
    '</h2><span class="value" id="reading' +
    row +
    '"></span></div><div class="pair"></div>';
  document.querySelector(".desk").append(group);
  for (let side = 0; side < 2; side++) {
    const index = 2 * row + side;
    const bit = 1 << index;
    const letter = letters[index];
    keys.set("Key" + letter, bit);
    const button = document.createElement("button");
    button.className = "action";
    button.id = codes[index];
    button.title = title + " – " + names[side] + " (" + codes[index] + ", " + letter + ")";
    button.setAttribute("aria-label", button.title);
    button.setAttribute(
      "aria-keyshortcuts",
      letter + (row === 2 ? (side ? " ArrowRight" : " ArrowLeft") : ""),
    );
    button.setAttribute("aria-pressed", "false");
    button.innerHTML =
      '<svg aria-hidden="true" class="' +
      (side ? "flip" : "") +
      '"><use href="#arrow"/></svg>' +
      names[side] +
      "<kbd>" +
      letter +
      "</kbd>";
    group.querySelector(".pair").append(button);
    buttons.push(button);
    button.onpointerdown = (event) => {
      if (event.button !== 0) return;
      button.setPointerCapture(event.pointerId);
      input(event.pointerId, bit);
    };
    button.onlostpointercapture =
      button.onpointercancel =
      button.onpointerup =
        (event) => input(event.pointerId, 0);
    button.oncontextmenu = (event) => event.preventDefault();
  }
}

// Only the view integrates velocity. The board drives LEDs and has no position sensor.
const limit = 260;
const velocity = [0, -0.15, 0.15];
const beam = byId("beam");
const lines = beam.querySelectorAll("line");
const labels = ["Dừng", "Trái", "Phải"];
const hint = byId("help").textContent;

const pads = [...document.querySelectorAll("#pads b")];
let driver, link, front, rear, raw, lastDisplay;
let mask, statusCode, gpio;

function move(x, direction) {
  return Math.max(-limit, Math.min(limit, x + 2 * velocity[direction]));
}

function applyFrame(data) {
  mask = data.mask;
  statusCode = data.status;
  for (const sample of data.samples) {
    gpio = sample;
    const a = gpio & 3;
    const b = (gpio >> 2) & 3;
    if (a === 3 || b === 3) return stopWithError("GPIO xung đột.");
    front = move(front, a);
    rear = move(rear, b);
  }
  if (GantryRuntime.boards) monitor(gpio, data.sent, data.forwarded);
  render();
}

function sendInputs() {
  driver?.setInputs({ buttons: raw, link, paused: document.hidden });
}

function clearInput() {
  held.clear();
  raw = 0;
  buttons.forEach((button) => button.setAttribute("aria-pressed", "false"));
  sendInputs();
}

function input(id, bit) {
  if (!driver || (!bit && !held.has(id))) return;
  if (bit) held.set(id, bit);
  else held.delete(id);
  raw = 0;
  for (const value of held.values()) raw |= value;
  sendInputs();
  buttons.forEach((button, i) => button.setAttribute("aria-pressed", String(!!(raw & (1 << i)))));
}
function monitor(gpio, sent, forwarded) {
  pads.forEach((pad, i) => {
    const on = Boolean(gpio & (1 << i));
    if (pad.title && pad.classList.contains("on") === on) return;
    pad.classList.toggle("on", on);
    pad.title = "GPIO " + (4 + i) + (on ? " HIGH" : " LOW");
  });
  show("traffic", sent ? "Đã chuyển " + forwarded + "/" + sent + " gói" : "Đang nạp firmware…");
}

function stopWithError(message) {
  driver?.close();
  driver = null;
  clearInput();
  monitor(0, 0, 0);
  show("traffic", "Đã dừng", true);
  show("state", "Lỗi mô phỏng", true);
  byId("fault").hidden = false;
  show("fault", message);
  for (const button of [...buttons, byId("link")]) button.disabled = true;
  show("reading0", "Dừng");
  show("reading1", "Dừng");
  show("mask", "mask=–");
  show("help", "Kiểm tra lại trình duyệt hoặc máy chủ rồi chọn Đặt lại.");
}

function show(id, text, warn = false) {
  const el = byId(id);
  if (el.textContent !== text) el.textContent = text;
  el.classList.toggle("warn", warn);
}
function reading(row, x, direction, conflict) {
  const edge = direction && x * velocity[direction] > 0 && Math.abs(x) === limit;
  const text = conflict ? "Xung đột" : edge ? "Tới mép" : labels[direction];
  show("reading" + row, text + " · " + Math.round(50 + (50 * x) / limit) + "%", !!(conflict || edge));
}
function render() {
  const status = statusCode,
    a = gpio & 3,
    b = (gpio >> 2) & 3;
  const display = [front, rear, status, mask, a, b, link].join("/");
  if (lastDisplay === display) return;
  lastDisplay = display;
  const x = 600 + front,
    y = 600 + rear;
  byId("frontCar").setAttribute("transform", "translate(" + x + " 112)");
  byId("rearCar").setAttribute("transform", "translate(" + y + " 356)");
  for (const line of lines) {
    line.setAttribute("x1", x);
    line.setAttribute("x2", y);
  }
  const angle = (Math.atan2(front - rear, 244) * 180) / Math.PI;
  byId("parcel").setAttribute("transform", "translate(" + (x + y) / 2 + " 234) rotate(" + angle + ")");
  const offset = Math.round((Math.abs(front - rear) * 100) / (2 * limit));
  beam.classList.toggle("angled", offset > 0);
  show(
    "state",
    mask === 255 ? "Khởi tạo" : ["Mất liên lạc", "Thả hết nút", "Sẵn sàng"][status],
    status !== 2,
  );
  const help = !link
    ? status
      ? "Đã ngắt tín hiệu. Bộ nhận đang chờ hết thời gian 250 ms."
      : "Hai đầu đã dừng. Nối lại tín hiệu và thả hết nút để tiếp tục."
    : status === 1
      ? "Bộ nhận đang khóa. Thả hết sáu nút trước khi nhấn lại."
      : offset && status === 2
        ? "Hai đầu đang lệch nhau. Chỉnh riêng từng đầu hoặc đặt lại để về giữa."
        : hint;
  show("help", help);
  show("mask", "mask=" + (mask === 255 ? "–" : mask));
  // Annotations describe conflicting TX requests only. Motion comes from the C++ receiver.
  const active = link && status === 2 ? mask : 0;
  reading(0, front, a, active & (1 | 16) && active & (2 | 32));
  reading(1, rear, b, active & (4 | 16) && active & (8 | 32));
  show("reading2", offset ? "Lệch " + offset + "%" : "Thẳng hàng", offset > 0);
}

function reset() {
  driver?.close();
  driver = null;
  clearInput();
  link = true;
  byId("link").querySelector("span").textContent = "Ngắt tín hiệu";
  front = rear = gpio = statusCode = 0;
  mask = 255;
  lastDisplay = "";
  byId("fault").hidden = true;
  byId("monitor").hidden = !GantryRuntime.boards;
  for (const button of [...buttons, byId("link")]) button.disabled = false;
  if (GantryRuntime.boards) monitor(0, 0, 0);
  render();
  try {
    driver = new GantryRuntime(applyFrame, stopWithError);
    sendInputs();
  } catch (error) {
    stopWithError(error.message);
  }
}

window.addEventListener("keydown", (event) => {
  if (event.altKey || event.metaKey || event.ctrlKey) return;
  let bit = keys.get(event.code);
  if (buttons.includes(event.target) && (event.code === "Space" || event.code === "Enter"))
    bit = 1 << buttons.indexOf(event.target);
  if (!bit) return;
  event.preventDefault();
  if (!event.repeat) input(event.code, bit);
});
window.addEventListener("keyup", (event) => input(event.code, 0));
window.addEventListener("blur", clearInput);
document.addEventListener("visibilitychange", clearInput);
byId("reset").onclick = reset;
byId("link").onclick = () => {
  link = !link;
  sendInputs();
  byId("link").querySelector("span").textContent = link ? "Ngắt tín hiệu" : "Nối lại tín hiệu";
  render();
};
function fit() {
  const art = byId("art");
  const ratio = art.clientWidth / art.clientHeight;
  const width = ratio < 2 ? 840 : 1200;
  const height = width / ratio;
  art.setAttribute("viewBox", [600 - width / 2, 240 - height / 2, width, height].join(" "));
}
fit();
window.addEventListener("resize", fit);
reset();
