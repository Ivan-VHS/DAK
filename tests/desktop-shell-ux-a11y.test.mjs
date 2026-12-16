import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";

const source = await readFile(new URL("../desktop/shell-ux-a11y.js", import.meta.url), "utf8");
const context = { window: {} };
vm.runInNewContext(source, context, { filename: "desktop/shell-ux-a11y.js" });
const { focusableElements, trapTab } = context.window.DAKShellUXA11y;

class FakeNode {
  constructor(attributes = {}, hidden = false) {
    this.attributes = attributes;
    this.hidden = hidden;
    this.focusCount = 0;
  }

  getAttribute(name) {
    return Object.hasOwn(this.attributes, name) ? this.attributes[name] : null;
  }

  focus() {
    this.focusCount += 1;
  }
}

function makeRoot(nodes = []) {
  return {
    nodes,
    attributes: {},
    focusCount: 0,
    querySelectorAll() { return this.nodes; },
    contains(node) { return this.nodes.includes(node); },
    setAttribute(name, value) { this.attributes[name] = value; },
    focus() { this.focusCount += 1; }
  };
}

function tabEvent(shiftKey = false) {
  return {
    key: "Tab",
    shiftKey,
    prevented: false,
    preventDefault() { this.prevented = true; }
  };
}

test("focusableElements excludes hidden and inaccessible controls", () => {
  const visible = new FakeNode();
  const hidden = new FakeNode({}, true);
  const ariaHidden = new FakeNode({ "aria-hidden": "true" });
  const ariaDisabled = new FakeNode({ "aria-disabled": "true" });
  const negativeTabIndex = new FakeNode({ tabindex: "-1" });
  const root = makeRoot([visible, hidden, ariaHidden, ariaDisabled, negativeTabIndex]);

  const result = focusableElements(root);
  assert.equal(result.length, 1);
  assert.equal(result[0], visible);
});

test("Tab wraps from the last control to the first control", () => {
  const first = new FakeNode();
  const last = new FakeNode();
  const root = makeRoot([first, last]);
  const event = tabEvent();

  assert.equal(trapTab(event, root, last), true);
  assert.equal(event.prevented, true);
  assert.equal(first.focusCount, 1);
});

test("Shift+Tab wraps from the first control to the last control", () => {
  const first = new FakeNode();
  const last = new FakeNode();
  const root = makeRoot([first, last]);
  const event = tabEvent(true);

  assert.equal(trapTab(event, root, first), true);
  assert.equal(event.prevented, true);
  assert.equal(last.focusCount, 1);
});

test("Tab inside a dialog remains native when focus is between controls", () => {
  const first = new FakeNode();
  const middle = new FakeNode();
  const last = new FakeNode();
  const root = makeRoot([first, middle, last]);
  const event = tabEvent();

  assert.equal(trapTab(event, root, middle), false);
  assert.equal(event.prevented, false);
  assert.equal(first.focusCount + middle.focusCount + last.focusCount, 0);
});

test("Tab returns focus to the dialog if focus unexpectedly leaves it", () => {
  const first = new FakeNode();
  const last = new FakeNode();
  const outside = new FakeNode();
  const root = makeRoot([first, last]);
  const event = tabEvent();

  assert.equal(trapTab(event, root, outside), true);
  assert.equal(event.prevented, true);
  assert.equal(first.focusCount, 1);
});

test("an empty dialog remains keyboard-contained", () => {
  const root = makeRoot();
  const event = tabEvent();

  assert.equal(trapTab(event, root, null), true);
  assert.equal(event.prevented, true);
  assert.equal(root.attributes.tabindex, "-1");
  assert.equal(root.focusCount, 1);
});
