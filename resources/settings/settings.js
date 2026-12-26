'use strict';

if(window.top !== window.self){
    document.documentElement.textContent = '';
    throw new Error('framed');
}

const state = {
    categories: [],
    revealed: false,
    items: [],
    strings: null,
    current: null,
    query: '',
    inputs: null,
    menus: null,
    inputEditing: false,
    inputBusy: false,
    engines: null,
    passwords: null,
    profiles: null,
    permissions: null,
    downloads: null,
    directory: null,
    directoryId: null,
    directoryAboveOpen: false,
    directoryTreeOpen: false,
    directoryTreeHeight: '',
    jumpTo: null,
};

const el = {
    nav: document.getElementById('nav'),
    main: document.getElementById('main'),
    empty: document.getElementById('empty'),
    search: document.getElementById('search'),
    toast: document.getElementById('toast'),
};

let toastTimer = 0;

function toast(message) {
    el.toast.textContent = message;
    el.toast.hidden = false;
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { el.toast.hidden = true; }, 2400);
}

async function api(endpoint, body) {
    const response = await fetch('/api/' + endpoint, body ? {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify(body),
    } : undefined);
    if (!response.ok) throw new Error(endpoint + ': ' + response.status);
    return response.json();
}

function sameValue(a, b) {
    if (Array.isArray(a) && Array.isArray(b))
        return a.length === b.length && a.every((v, i) => v === b[i]);
    return a === b;
}

const controls = {
    bool: {
        make: () => Object.assign(document.createElement('input'), {type: 'checkbox'}),
        read: (node) => node.checked,
        write: (node, value) => { node.checked = value; },
        event: 'change',
    },
    int: {
        make: () => Object.assign(document.createElement('input'), {type: 'number', step: '1'}),
        read: (node) => node.value.trim() === '' ? null : Number(node.value),
        write: (node, value) => { node.value = value; },
        event: 'change',
    },
    text: {
        make: () => Object.assign(document.createElement('input'), {type: 'text'}),
        read: (node) => node.value,
        write: (node, value) => { node.value = value; },
        event: 'change',
    },
    directory: {
        make: () => Object.assign(document.createElement('input'),
                                 {type: 'text', spellcheck: false}),
        read: (node) => node.value,
        write: (node, value) => { node.value = value; },
        event: 'change',
    },
    choice: {
        make: (item) => {
            const node = document.createElement('select');
            item.choices.forEach((choice, i) => {
                const option = document.createElement('option');
                option.value = choice;
                option.textContent = (item.choiceLabels && item.choiceLabels[i]) || choice;
                node.appendChild(option);
            });
            return node;
        },
        read: (node) => node.value,
        write: (node, value) => { node.value = value; },
        event: 'change',
    },
    textlist: {
        make: () => Object.assign(document.createElement('textarea'), {spellcheck: false}),
        read: (node) => node.value.split('\n').map(s => s.trim()).filter(s => s !== ''),
        write: (node, value) => { node.value = (value || []).join('\n'); },
        event: 'change',
        wide: true,
    },
    color: {
        make: (item) => {
            const node = document.createElement('div');
            node.className = 'swatches';
            node.setAttribute('role', 'group');
            const swatch = (value, title) => {
                const button = document.createElement('button');
                button.type = 'button';
                button.className = 'swatch' + (value ? '' : ' system');
                button.dataset.value = value;
                button.title = title;
                button.setAttribute('aria-label', title);
                if (value) button.style.backgroundColor = value;
                else button.textContent = state.strings.colorSystem;
                button.addEventListener('click', () => {
                    node.dataset.value = value;
                    node.dispatchEvent(new Event('change'));
                });
                return button;
            };
            node.appendChild(swatch('', state.strings.colorSystem));
            for (const value of COLOR_SWATCHES) node.appendChild(swatch(value, value));
            const pick = document.createElement('button');
            pick.type = 'button';
            pick.className = 'browse pick';
            const chip = document.createElement('span');
            chip.className = 'chip';
            pick.appendChild(chip);
            pick.appendChild(document.createTextNode(state.strings.colorPick));
            pick.addEventListener('click', async () => {
                pick.dataset.busy = 'true';
                pick.disabled = true;
                try {
                    const reply = await api('pick-color', {key: item.key});
                    if (reply.error) throw new Error(reply.error);
                    if (!reply.color) return;
                    node.dataset.value = reply.color;
                    node.dispatchEvent(new Event('change'));
                } catch (e) {
                    toast(state.strings.failed);
                } finally {
                    delete pick.dataset.busy;
                    pick.disabled = false;
                    refreshApplicability();
                }
            });
            node.appendChild(pick);
            return node;
        },
        read: (node) => node.dataset.value || '',
        write: (node, value) => {
            node.dataset.value = value || '';
            let preset = false;
            for (const button of node.querySelectorAll('.swatch')) {
                const on = button.dataset.value === (value || '');
                button.setAttribute('aria-pressed', on ? 'true' : 'false');
                if (on) preset = true;
            }
            const pick = node.querySelector('.pick');
            pick.classList.toggle('chosen', !preset);
            pick.title = value || '';
            const chip = pick.querySelector('.chip');
            chip.style.backgroundColor = value || '';
        },
        event: 'change',
    },
};

const COLOR_SWATCHES = ['#000000', '#1f1f1f', '#3a3a3a', '#808080', '#c8c8c8', '#ffffff'];

function noticeLine(text) {
    const line = document.createElement('p');
    line.className = 'notice';
    line.textContent = text;
    return line;
}

function buildRow(item) {
    const control = controls[item.type];
    const row = document.createElement('div');
    row.className = 'row' + (control.wide ? ' wide' : '');
    row.dataset.key = item.key;

    const text = document.createElement('div');
    text.className = 'text';

    const label = document.createElement('label');
    label.className = 'label';
    label.textContent = item.label;
    if (item.needsRestart) {
        const badge = document.createElement('span');
        badge.className = 'restart';
        badge.textContent = state.strings.restart;
        label.appendChild(badge);
    }
    text.appendChild(label);

    if (item.hint) {
        const hint = document.createElement('span');
        hint.className = 'hint';
        hint.textContent = item.hint;
        text.appendChild(hint);
    }

    if (item.appliesWhen) {
        const note = document.createElement('span');
        note.className = 'hint note';
        note.hidden = true;
        text.appendChild(note);
    }
    if (item.key === 'webview/@SavePasswords' &&
        state.categories.some(category => category.name === 'passwords')) {
        const link = document.createElement('a');
        link.className = 'hint link';
        link.href = '#passwords';
        link.textContent = state.strings.openPasswords;
        text.appendChild(link);
    }
    if (item.key === 'network/@RememberPermissions' &&
        state.categories.some(category => category.name === 'permissions')) {
        const link = document.createElement('a');
        link.className = 'hint link';
        link.href = '#permissions';
        link.textContent = state.strings.openPermissions;
        text.appendChild(link);
    }
    row.appendChild(text);

    const holder = document.createElement('div');
    holder.className = 'control';

    const node = control.make(item);
    node.id = 'c-' + item.key.replace(/[^A-Za-z0-9]/g, '-');
    label.setAttribute('for', node.id);
    if (item.placeholder) node.placeholder = item.placeholder;
    control.write(node, item.value);
    holder.appendChild(node);

    let browse = null;
    if (item.picker) {
        browse = document.createElement('button');
        browse.className = 'browse';
        browse.type = 'button';
        browse.textContent = state.strings.browse;
        holder.appendChild(browse);
    }

    const reset = document.createElement('button');
    reset.className = 'reset';
    reset.type = 'button';
    reset.textContent = state.strings.reset;
    reset.title = state.strings.resetTitle;
    holder.appendChild(reset);

    row.appendChild(holder);

    const markChanged = () => {
        row.classList.toggle('changed', !sameValue(item.value, item.fallback));
    };
    markChanged();

    const saveValue = async (value) => {
        if (value === null) {
            control.write(node, item.value);
            return false;
        }
        try {
            const reply = await api('set', {key: item.key, value: value});
            if (reply.error) throw new Error(reply.error);
            item.value = reply.value;
            control.write(node, item.value);
            row.classList.remove('invalid');
            markChanged();
            refreshApplicability();
            toast(item.needsRestart ? state.strings.savedRestart : state.strings.saved);
            return true;
        } catch (e) {
            row.classList.add('invalid');
            toast(state.strings.failed);
            return false;
        }
    };

    node.addEventListener(control.event, async () => {
        await saveValue(control.read(node));
    });

    if (browse) browse.addEventListener('click', async () => {
        browse.dataset.busy = 'true';
        browse.disabled = true;
        try {
            const reply = await api('pick-directory', {key: item.key});
            if (reply.error) throw new Error(reply.error);
            if (!reply.path) return;

            let value = control.read(node);
            if (Array.isArray(value)) {
                if (value.includes(reply.path)) return;
                value.push(reply.path);
            } else {
                value = reply.path;
            }
            control.write(node, value);
            await saveValue(value);
        } catch (e) {
            row.classList.add('invalid');
            toast(state.strings.failed);
        } finally {
            delete browse.dataset.busy;
            browse.disabled = false;
            refreshApplicability();
        }
    });

    reset.addEventListener('click', async () => {
        const reply = await api('reset', {key: item.key});
        item.value = reply.value;
        control.write(node, item.value);
        row.classList.remove('invalid');
        markChanged();
        refreshApplicability();
        toast(item.needsRestart ? state.strings.savedRestart : state.strings.saved);
    });

    return row;
}

const ARROWS = {U: '↑', D: '↓', R: '→', L: '←',
                UR: '↗', UL: '↖', DR: '↘', DL: '↙'};
const MOUSE_BUTTONS = ['LeftButton', 'RightButton', 'MidButton', 'ExtraButton1', 'ExtraButton2'];
const WHEELS = ['WheelUp', 'WheelDown'];

function inputWord(token) {
    return (state.inputs.strings[token]) || token;
}

function inputText(table, entry) {
    if (table.kind === 'keys')
        return (entry.parts || []).map(stroke => stroke.join('+')).join(', ') + ' ' + entry.input;
    if (table.kind === 'mouse')
        return entry.input.split('+').map(inputWord).join('+') + ' ' + entry.input;
    return entry.input.split(',').map(s => ARROWS[s] || s).join(' ') + ' ' + entry.input;
}

function inputMatches(table, entry, query) {
    if (!query) return true;
    const haystack = (table.label + ' ' + entry.label + ' ' + entry.action + ' ' +
                      inputText(table, entry)).toLowerCase();
    return query.split(/\s+/).every(word => haystack.includes(word));
}

function kbd(text) {
    const node = document.createElement('kbd');
    node.textContent = text;
    return node;
}

function drawInput(table, entry) {
    const holder = document.createElement('span');
    holder.className = 'input';
    const joiner = (text) => {
        const node = document.createElement('span');
        node.className = 'joiner';
        node.textContent = text;
        return node;
    };

    if (table.kind === 'keys' && entry.parts) {
        entry.parts.forEach((stroke, i) => {
            if (i) holder.appendChild(joiner(', '));
            stroke.forEach((part, j) => {
                if (j) holder.appendChild(joiner('+'));
                holder.appendChild(kbd(part));
            });
        });
    } else if (table.kind === 'mouse') {
        entry.input.split('+').forEach((token, i) => {
            if (i) holder.appendChild(joiner('+'));
            holder.appendChild(kbd(inputWord(token)));
        });
    } else if (table.kind === 'gesture') {
        for (const stroke of entry.input.split(',')) {
            const node = document.createElement('span');
            node.className = 'stroke';
            node.textContent = ARROWS[stroke] || stroke;
            node.title = stroke;
            holder.appendChild(node);
        }
    } else {
        holder.appendChild(kbd(entry.input));
    }
    return holder;
}

function actionWords(query) {
    return query.toLowerCase().split(/\s+/u).filter(Boolean);
}
function actionMatches(action, groupLabel, words) {
    const text = (action.label + ' ' + action.name + ' ' + groupLabel).toLowerCase();
    return words.every(word => text.includes(word));
}

function actionGroups(table) {
    return table.groups || state.inputs.vocabularies[table.vocabulary];
}

let closeActionPicker = null;

function actionSelect(table, value) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'action';
    button.setAttribute('aria-haspopup', 'listbox');
    button.setAttribute('aria-expanded', 'false');
    button.value = value || 'NoAction';
    button.textContent = button.value;
    for (const group of actionGroups(table)) {
        for (const action of group.actions) {
            if (action.name === button.value) button.textContent = action.label;
        }
    }
    button.addEventListener('click', () => {
        if (button.getAttribute('aria-expanded') === 'true') closeActionPicker();
        else openActionPicker(button, table);
    });
    button.addEventListener('keydown', e => {
        if (e.key !== 'ArrowDown') return;
        e.preventDefault();
        openActionPicker(button, table);
    });
    return button;
}

function openActionPicker(button, table) {
    if (closeActionPicker) closeActionPicker();

    const picker = document.createElement('div');
    picker.className = 'action-picker';
    const field = document.createElement('input');
    field.type = 'text';
    field.placeholder = state.inputs.strings.searchAction;
    field.spellcheck = false;
    const list = document.createElement('div');
    list.className = 'list';
    list.setAttribute('role', 'listbox');
    picker.append(field, list);

    let options = [];
    let active = -1;
    const setActive = index => {
        if (options[active]) options[active].classList.remove('active');
        active = index;
        if (!options[active]) return;
        options[active].classList.add('active');
        options[active].scrollIntoView({block: 'nearest'});
    };

    const close = () => {
        closeActionPicker = null;
        button.setAttribute('aria-expanded', 'false');
        picker.remove();
        document.removeEventListener('pointerdown', onOutside, true);
        window.removeEventListener('scroll', onScroll, true);
        window.removeEventListener('resize', close);
    };
    const onOutside = e => { if (e.target !== button && !picker.contains(e.target)) close(); };
    const onScroll = e => { if (!picker.contains(e.target)) close(); };
    const choose = action => {
        close();
        button.focus();
        if (action.name === button.value) return;
        button.value = action.name;
        button.textContent = action.label;
        button.dispatchEvent(new Event('change'));
    };

    const draw = () => {
        const words = actionWords(field.value);
        list.textContent = '';
        options = [];
        active = -1;
        for (const group of actionGroups(table)) {
            const actions = group.actions.filter(a => actionMatches(a, group.label, words));
            if (!actions.length) continue;
            const heading = document.createElement('div');
            heading.className = 'group';
            heading.textContent = group.label;
            list.appendChild(heading);
            for (const action of actions) {
                const option = document.createElement('div');
                option.className = 'option';
                option.setAttribute('role', 'option');
                option.textContent = action.label;
                option.addEventListener('pointerdown', e => {
                    e.preventDefault();
                    choose(action);
                });
                option.addEventListener('pointermove', () => {
                    if (options[active] !== option) setActive(options.indexOf(option));
                });
                option.action = action;
                list.appendChild(option);
                options.push(option);
            }
        }
    };
    field.addEventListener('input', () => {
        draw();
        setActive(options.length ? 0 : -1);
    });
    field.addEventListener('keydown', e => {
        if (e.isComposing) return;
        if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
            e.preventDefault();
            if (!options.length) return;
            const step = e.key === 'ArrowDown' ? 1 : -1;
            setActive((active + step + options.length) % options.length);
        } else if (e.key === 'Enter') {
            e.preventDefault();
            if (options[active]) choose(options[active].action);
        } else if (e.key === 'Escape') {
            e.preventDefault();
            e.stopPropagation();
            close();
            button.focus();
        }
    });

    document.body.appendChild(picker);
    draw();

    const rect = button.getBoundingClientRect();
    const margin = 8;
    const below = window.innerHeight - rect.bottom - margin;
    const above = rect.top - margin;
    const room = below >= above || below >= picker.offsetHeight ? below : above;
    picker.style.maxHeight = `${Math.min(room, window.innerHeight * 0.6)}px`;
    picker.style.width = `${Math.max(rect.width, 260)}px`;
    picker.style.left = `${Math.max(margin, Math.min(rect.left, window.innerWidth - picker.offsetWidth - margin))}px`;
    if (room === below) picker.style.top = `${rect.bottom + 2}px`;
    else picker.style.bottom = `${window.innerHeight - rect.top + 2}px`;

    setActive(options.findIndex(o => o.action.name === button.value));
    field.focus();
    closeActionPicker = close;
    button.setAttribute('aria-expanded', 'true');
    document.addEventListener('pointerdown', onOutside, true);
    window.addEventListener('scroll', onScroll, true);
    window.addEventListener('resize', close);
}

function heldBack(table, entry) {
    if (table.kind === 'keys' && table.singleKeysHeld && entry.single && state.inputs.singleKeysOff)
        return state.inputs.strings.singleKeyOff;
    if (table.kind === 'gesture' && entry.diagonal && state.inputs.fourWayGestures)
        return state.inputs.strings.diagonalOff;
    return '';
}

function inputKey(input) {
    const parts = input.endsWith('+') ? [...input.slice(0, -2).split('+'), '+'] : input.split('+');
    const last = parts.pop();
    return parts.sort().concat(last).join('+');
}

function replaceTable(described) {
    const tables = state.inputs.tables;
    const i = tables.findIndex(t => t.group === described.group);
    if (i >= 0) tables[i] = described;
}

let inputWrites = 0;

function holdInputs() {
    if (closeActionPicker) closeActionPicker();
    state.inputBusy = true;
    for (const node of el.main.querySelectorAll('.input-table button, .input-table select, .input-table input'))
        node.disabled = true;
}

async function writeTable(table, entries) {
    if (state.inputBusy) return false;
    ++inputWrites;
    holdInputs();
    try {
        const reply = await api('input-set', {
            group: table.group,
            entries: entries.map(e => ({input: e.input, action: e.action})),
        });
        if (reply.error) throw new Error(reply.error);
        replaceTable(reply);
        toast(state.strings.saved);
        return true;
    } catch (e) {
        toast(state.strings.failed);
        return false;
    } finally {
        state.inputBusy = false;
        render();
    }
}

async function resetTable(table) {
    if (state.inputBusy) return;
    ++inputWrites;
    holdInputs();
    try {
        const reply = await api('input-reset', {group: table.group});
        if (reply.error) throw new Error(reply.error);
        replaceTable(reply);
        toast(state.strings.saved);
    } catch (e) {
        toast(state.strings.failed);
    } finally {
        state.inputBusy = false;
        render();
    }
}

function refocus(node) {
    if (node && (!document.activeElement || document.activeElement === document.body))
        node.focus({preventScroll: true});
}

function refocusRemoval(rows, at, adder) {
    const row = rows[Math.min(at, rows.length - 1)];
    const cross = row && row.querySelector('.remove');
    refocus(cross && !cross.disabled ? cross : adder && adder.querySelector('button, input'));
}

const inputTable = group => el.main.querySelector(`.input-table[data-group="${group}"]`);
const bindingRows = group => [...el.main.querySelectorAll(`.input-table[data-group="${group}"] .bindings > .binding`)];
const bindingOf = (group, input) => bindingRows(group).find(row => inputKey(row.dataset.input) === inputKey(input));

function bindingRow(table, entry, index) {
    const words = state.inputs.strings;
    const row = document.createElement('div');
    row.className = 'binding';
    row.dataset.input = entry.input;
    if (!entry.isDefault) row.classList.add('changed');
    if (!entry.known) row.title = words.unknown;

    const why = heldBack(table, entry);
    if (why) {
        row.classList.add('inactive');
        row.title = why;
    }

    row.appendChild(drawInput(table, entry));

    if (state.inputEditing) {
        const select = actionSelect(table, entry.action);
        select.addEventListener('change', async () => {
            const entries = table.entries.slice();
            entries[index] = {input: entry.input, action: select.value};
            if (await writeTable(table, entries)) showBinding(table.group, entry.input);
            const now = bindingOf(table.group, entry.input);
            refocus(now && now.querySelector('.action'));
        });
        row.appendChild(select);

        const remove = document.createElement('button');
        remove.type = 'button';
        remove.className = 'remove';
        remove.textContent = '×';
        remove.title = words.remove;
        remove.setAttribute('aria-label', words.remove);
        remove.addEventListener('click', async () => {
            const at = bindingRows(table.group).indexOf(row);
            await writeTable(table, table.entries.filter((_, i) => i !== index));
            const section = inputTable(table.group);
            refocusRemoval(bindingRows(table.group), at, section && section.querySelector('.adding'));
        });
        row.appendChild(remove);
    } else {
        const label = document.createElement('span');
        label.className = 'does';
        label.textContent = entry.label || entry.action || '—';
        row.appendChild(label);
    }
    return row;
}

const NAMED_KEYS = {
    ArrowUp: 'Up', ArrowDown: 'Down', ArrowLeft: 'Left', ArrowRight: 'Right',
    PageUp: 'PgUp', PageDown: 'PgDown', Home: 'Home', End: 'End',
    Insert: 'Ins', Delete: 'Del', Escape: 'Esc', Tab: 'Tab',
    Backspace: 'Backspace', Enter: 'Return', ' ': 'Space', Pause: 'Pause',
    ContextMenu: 'Menu', PrintScreen: 'Print',
};

function keyName(event) {
    if (event.key === 'Tab' && event.shiftKey) return 'Backtab';
    if (NAMED_KEYS[event.key]) return NAMED_KEYS[event.key];
    if (/^F\d{1,2}$/.test(event.key)) return event.key;
    if (event.key.length === 1) return event.key.toUpperCase();
    return '';
}

let stopRecording = null;

function keyRecorder(onChange) {
    const words = state.inputs.strings;
    const recorder = document.createElement('button');
    recorder.type = 'button';
    recorder.className = 'recorder';
    recorder.textContent = words.pressKey;

    let recording = false;
    const hold = (on) => { api('input-recording', {on}).catch(() => {}); };
    const stop = () => {
        recording = false;
        stopRecording = null;
        hold(false);
        recorder.classList.remove('recording');
        window.removeEventListener('keydown', onKey, true);
    };
    const onKey = (event) => {
        event.preventDefault();
        event.stopPropagation();
        if (['Control', 'Shift', 'Alt', 'Meta'].includes(event.key)) return;
        const name = keyName(event);
        if (!name) return;
        const parts = [];
        if (event.ctrlKey)  parts.push('Ctrl');
        if (event.altKey)   parts.push('Alt');
        if (event.shiftKey) parts.push('Shift');
        if (event.metaKey)  parts.push('Meta');
        parts.push(name);
        const value = parts.join('+');
        stop();
        recorder.textContent = value.replace('Backtab', 'Tab');
        onChange(value);
    };
    recorder.addEventListener('click', () => {
        if (recording) return;
        recording = true;
        stopRecording = stop;
        hold(true);
        recorder.classList.add('recording');
        recorder.textContent = words.recording;
        onChange('');
        window.addEventListener('keydown', onKey, true);
    });
    recorder.addEventListener('blur', () => {
        if (!recording) return;
        stop();
        recorder.textContent = words.pressKey;
    });
    return recorder;
}

function mouseBuilder(onChange) {
    const words = state.inputs.strings;
    const holder = document.createElement('span');
    holder.className = 'builder';

    const boxes = ['Shift', 'Ctrl', 'Alt'].map(name => {
        const label = document.createElement('label');
        const box = Object.assign(document.createElement('input'), {type: 'checkbox'});
        box.dataset.name = name;
        label.append(box, name);
        holder.appendChild(label);
        return box;
    });

    const held = document.createElement('select');
    held.className = 'short';
    held.appendChild(Object.assign(document.createElement('option'),
                                   {value: '', textContent: words.nothingHeld}));
    for (const button of MOUSE_BUTTONS)
        held.appendChild(Object.assign(document.createElement('option'),
                                       {value: button, textContent: words.held + ': ' + inputWord(button)}));
    holder.appendChild(held);

    const last = document.createElement('select');
    last.className = 'short';
    last.appendChild(Object.assign(document.createElement('option'), {value: '', textContent: '\u2014'}));
    for (const token of MOUSE_BUTTONS.concat(WHEELS))
        last.appendChild(Object.assign(document.createElement('option'),
                                       {value: token, textContent: inputWord(token)}));
    holder.appendChild(last);

    const update = () => {
        if (!last.value) { onChange(''); return; }
        const parts = boxes.filter(b => b.checked).map(b => b.dataset.name);
        if (held.value) parts.push(held.value);
        if (!parts.length && (last.value === 'LeftButton' || last.value === 'RightButton')) {
            onChange('');
            return;
        }
        parts.push(last.value);
        onChange(parts.join('+'));
    };
    for (const node of [...boxes, held, last]) node.addEventListener('change', update);
    return holder;
}

function gestureBuilder(onChange) {
    const words = state.inputs.strings;
    const holder = document.createElement('span');
    holder.className = 'builder';
    const strokes = [];

    const preview = document.createElement('span');
    preview.className = 'input preview';

    const redraw = () => {
        preview.textContent = strokes.map(s => ARROWS[s]).join(' ');
        onChange(strokes.join(','));
    };

    for (const stroke of ['U', 'D', 'L', 'R', 'UL', 'UR', 'DL', 'DR']) {
        const arrow = document.createElement('button');
        arrow.type = 'button';
        arrow.className = 'arrow';
        if (stroke.length === 2 && state.inputs.fourWayGestures) {
            arrow.classList.add('inactive');
            arrow.title = words.diagonalOff;
        }
        arrow.textContent = ARROWS[stroke];
        arrow.addEventListener('click', () => {
            if (strokes[strokes.length - 1] === stroke) return;
            strokes.push(stroke);
            redraw();
        });
        holder.appendChild(arrow);
    }
    const clear = document.createElement('button');
    clear.type = 'button';
    clear.className = 'arrow';
    clear.textContent = words.clear;
    clear.addEventListener('click', () => { strokes.length = 0; redraw(); });
    holder.append(clear, preview);
    return holder;
}

function addRow(table) {
    const words = state.inputs.strings;
    const row = document.createElement('div');
    row.className = 'binding adding';

    const taken = document.createElement('span');
    taken.className = 'taken';
    taken.setAttribute('role', 'status');

    let input = '';
    const add = document.createElement('button');
    add.type = 'button';
    add.className = 'browse';
    add.textContent = words.add;
    add.disabled = true;

    const onChange = (value) => {
        input = value;
        add.disabled = !value;
        const held = value && table.entries.find(e => inputKey(e.input) === inputKey(value));
        taken.textContent = held ? words.taken.replace('%1', () => held.label || held.action) : '';
    };
    const builder = table.kind === 'keys'  ? keyRecorder(onChange)
                  : table.kind === 'mouse' ? mouseBuilder(onChange)
                  : gestureBuilder(onChange);
    const select = actionSelect(table, 'NoAction');

    add.addEventListener('click', async () => {
        if (!input) return;
        if (await writeTable(table, table.entries.concat([{input: input, action: select.value}])))
            showBinding(table.group, input);
        const section = inputTable(table.group);
        const adder = section && section.querySelector('.adding');
        refocus(adder && adder.querySelector('button, input'));
    });

    row.append(builder, select, add, taken);
    return row;
}

function showBinding(group, input) {
    const row = bindingOf(group, input);
    if (!row) return;
    const section = inputTable(group);
    const over = () => Math.max(...[...document.querySelectorAll('header, .input-contents'), section.querySelector('.table-pin')]
        .map(node => node ? node.getBoundingClientRect().bottom : 0)) - row.getBoundingClientRect().top;
    if (over() > 0 || row.getBoundingClientRect().bottom > window.innerHeight) {
        row.scrollIntoView({block: 'center'});
        if (over() > 0) window.scrollBy(0, -over());
    }
    row.classList.add('spot');
    setTimeout(() => row.classList.remove('spot'), 1800);
}

const removedOpen = new Set();

function removedLine(table) {
    const words = state.inputs.strings;
    const line = document.createElement('div');
    line.className = 'removed';
    const items = document.createElement('div');
    items.className = 'items';
    for (const text of [table.removedLead, ...table.removed]) {
        const item = document.createElement('span');
        item.textContent = text;
        items.appendChild(item);
    }
    const more = document.createElement('button');
    more.type = 'button';
    more.className = 'link';
    more.hidden = true;
    line.append(items, more);

    const fit = () => {
        const open = removedOpen.has(table.group);
        line.classList.toggle('open', open);
        more.setAttribute('aria-expanded', String(open));
        const left = () => [...items.children].filter(i => i.offsetTop > items.firstChild.offsetTop).length;
        more.hidden = true;
        more.hidden = !left();
        more.textContent = open ? words.less : words.more.replace('%1', left());
        if (!open && !more.hidden) more.textContent = words.more.replace('%1', left());
    };
    more.addEventListener('click', () => {
        if (!removedOpen.delete(table.group)) removedOpen.add(table.group);
        fit();
    });
    new ResizeObserver(fit).observe(line);
    return line;
}

const pinned = new ResizeObserver(([entry]) => placePins(entry.target));

function placePins(contents) {
    document.documentElement.style.setProperty('--pin-top',
        document.querySelector('header').offsetHeight + contents.offsetHeight + 'px');
}

function watchPins(contents) {
    placePins(contents);
    pinned.observe(contents);
}

function appendDifferences(section, table) {
    for (const text of [table.moved, table.missing]) {
        if (!text) continue;
        const line = document.createElement('p');
        line.className = 'hint difference';
        line.textContent = text;
        section.appendChild(line);
    }
}

function inputSection(table, query) {
    const words = state.inputs.strings;
    const indexed = table.entries.map((entry, index) => ({entry, index}));
    const shown = indexed.filter(({entry}) => inputMatches(table, entry, query));
    if (query && !shown.length) return null;

    const section = document.createElement('section');
    section.className = 'input-table';
    section.dataset.group = table.group;

    const head = document.createElement('div');
    head.className = 'input-head';
    const title = document.createElement('h3');
    title.textContent = table.label;
    if (table.changed) {
        const badge = document.createElement('span');
        badge.className = 'restart';
        badge.textContent = words.changed;
        title.appendChild(badge);
    }
    head.appendChild(title);
    if (state.inputEditing && table.changed) {
        const reset = document.createElement('button');
        reset.type = 'button';
        reset.className = 'reset visible';
        reset.textContent = words.resetTable;
        reset.addEventListener('click', () => resetTable(table));
        head.appendChild(reset);
    }
    const editing = state.inputEditing && !query;
    if (editing) {
        const pin = document.createElement('div');
        pin.className = 'table-pin';
        const bar = document.createElement('div');
        bar.className = 'table-bar';
        bar.append(head, addRow(table));
        if (table.removed.length) bar.appendChild(removedLine(table));
        pin.appendChild(bar);
        section.appendChild(pin);
    } else {
        section.appendChild(head);
    }

    if (table.hint) {
        const hint = document.createElement('p');
        hint.className = 'hint';
        hint.textContent = table.hint;
        section.appendChild(hint);
    }

    const why = shown.map(({entry}) => heldBack(table, entry)).find(Boolean);
    if (why) {
        const legend = document.createElement('p');
        legend.className = 'hint';
        legend.textContent = words.dimmed.replace('%1', why) + ' ';
        const key = table.kind === 'keys' ? 'webview/@EnableSingleKeyShortcut'
                  : table.kind === 'gesture' ? 'webview/@GestureMode' : null;
        if (key && state.items.some(i => i.key === key)) {
            const link = document.createElement('a');
            link.className = 'link';
            link.href = '#page';
            link.textContent = words.openSetting;
            link.addEventListener('click', (event) => {
                event.preventDefault();
                jumpToSetting(key);
            });
            legend.appendChild(link);
        }
        section.appendChild(legend);
    }

    const list = document.createElement('div');
    list.className = 'bindings';
    for (const {entry, index} of shown) list.appendChild(bindingRow(table, entry, index));
    if (!table.entries.length) {
        const empty = document.createElement('p');
        empty.className = 'hint';
        empty.textContent = words.empty;
        list.appendChild(empty);
    }
    section.appendChild(list);
    if (!query && !editing) appendDifferences(section, table);
    return {section, count: shown.length};
}

function inputContents(sections) {
    const nav = document.createElement('section');
    nav.className = 'input-contents';
    const lead = document.createElement('span');
    lead.className = 'lead';
    lead.textContent = state.inputs.strings.jumpTo;
    nav.appendChild(lead);
    for (const section of sections) {
        const title = section.querySelector('.input-head h3');
        const link = document.createElement('button');
        link.type = 'button';
        link.className = 'link';
        link.textContent = title ? title.firstChild.textContent : section.dataset.group;
        link.addEventListener('click', () => section.scrollIntoView({block: 'start'}));
        nav.appendChild(link);
    }
    return nav;
}

function inputToolbar(heading) {
    const words = state.inputs.strings;
    const bar = document.createElement('section');
    bar.className = 'input-toolbar';
    const title = document.createElement('h3');
    title.className = 'group';
    title.textContent = heading || words.assignments;
    bar.appendChild(title);
    const edit = document.createElement('button');
    edit.type = 'button';
    edit.className = 'browse';
    edit.textContent = state.inputEditing ? words.done : words.edit;
    edit.setAttribute('aria-pressed', String(state.inputEditing));
    edit.addEventListener('click', () => {
        state.inputEditing = !state.inputEditing;
        render();
    });
    bar.appendChild(edit);
    return bar;
}

const floatingToggle = {node: null, observer: null};

function hideFloatingToggle() {
    if (floatingToggle.observer) floatingToggle.observer.disconnect();
    floatingToggle.observer = null;
    if (floatingToggle.node) floatingToggle.node.hidden = true;
}

function tableInView() {
    const header = document.querySelector('header').getBoundingClientRect().bottom;
    for (const section of el.main.querySelectorAll('.input-table')) {
        const margin = parseFloat(getComputedStyle(section).scrollMarginTop) || 0;
        if (section.getBoundingClientRect().bottom > Math.max(header, margin) + 1) return section.dataset.group;
    }
    return null;
}

function watchFloatingToggle(toolbar) {
    if (floatingToggle.observer) floatingToggle.observer.disconnect();
    if (!floatingToggle.node) {
        const toggle = document.createElement('button');
        toggle.type = 'button';
        toggle.id = 'input-toggle';
        toggle.hidden = true;
        toggle.addEventListener('click', () => {
            const group = tableInView();
            state.inputEditing = !state.inputEditing;
            render();
            const section = group && el.main.querySelector(`.input-table[data-group="${group}"]`);
            if (section) section.scrollIntoView({block: 'start'});
        });
        document.body.appendChild(toggle);
        floatingToggle.node = toggle;
    }
    const words = state.inputs.strings;
    floatingToggle.node.textContent = state.inputEditing ? words.done : words.edit;
    floatingToggle.node.setAttribute('aria-pressed', String(state.inputEditing));
    floatingToggle.observer = new IntersectionObserver((entries) => {
        floatingToggle.node.hidden = entries[entries.length - 1].isIntersecting;
    });
    floatingToggle.observer.observe(toolbar);
}

function renderInputs(query, searching, label, headed) {
    let shown = 0;
    const sections = [];
    for (const table of state.inputs.tables) {
        const drawn = inputSection(table, query);
        if (!drawn) continue;
        sections.push(drawn.section);
        shown += drawn.count;
    }
    if (!sections.length) return 0;

    if (searching && !headed) {
        const heading = document.createElement('section');
        const h2 = document.createElement('h2');
        h2.textContent = label;
        heading.appendChild(h2);
        el.main.appendChild(heading);
    }
    const toolbar = inputToolbar();
    el.main.appendChild(toolbar);
    const contents = sections.length > 1 ? inputContents(sections) : null;
    if (contents) el.main.appendChild(contents);
    for (const section of sections) el.main.appendChild(section);
    if (contents && !searching) watchPins(contents);
    watchFloatingToggle(toolbar);
    if (state.inputBusy) holdInputs();
    return Math.max(shown, 1);
}

async function refreshInputs() {
    try {
        const writes = inputWrites;
        const inputs = await api('inputs');
        if (inputWrites !== writes) return;
        state.inputs = inputs;
        render();
    } catch (e) {
    }
}

function menuMatches(table, entry, query) {
    if (!query) return true;
    const haystack = (table.label + ' ' + entry.label + ' ' + entry.name).toLowerCase();
    return query.split(/\s+/).every(word => haystack.includes(word));
}

function replaceMenu(described) {
    const tables = state.menus.tables;
    const i = tables.findIndex(t => t.group === described.group);
    if (i >= 0) tables[i] = {...tables[i], ...described};
}

async function sendMenu(endpoint, bodies) {
    if (state.inputBusy) return false;
    holdInputs();
    try {
        for (const body of bodies) {
            const reply = await api(endpoint, body);
            if (reply.error) throw new Error(reply.error);
            replaceMenu(reply);
        }
        toast(state.strings.saved);
        return true;
    } catch (e) {
        toast(state.strings.failed);
        return false;
    } finally {
        state.inputBusy = false;
        render();
    }
}

function writeMenu(table, names) {
    return sendMenu('menu-set', [{group: table.group, names}]);
}

function resetMenu(tables) {
    return sendMenu('menu-reset', tables.map(table => ({group: table.group})));
}

function menuButton(className, text, title, onClick) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = className;
    button.textContent = text;
    button.title = title;
    button.setAttribute('aria-label', title);
    button.addEventListener('click', onClick);
    return button;
}

const MOVE_KEYS = ['ArrowUp', 'ArrowDown', 'Home', 'End'];
let stopDrag = null;
let moving = false;

function rowsWithGrip(list) {
    return [...list.children].filter(row => row.querySelector(':scope > .grip'));
}

function focusGrip(list, at) {
    const row = list && rowsWithGrip(list)[at];
    if (row) row.querySelector(':scope > .grip').focus();
}

function gripButton(row, name, title, onMove) {
    const grip = menuButton('grip', '⠿', title, () => {});
    grip.setAttribute('aria-label', name + ': ' + title);

    const commit = async (from, to) => {
        const swallow = e => { if (MOVE_KEYS.includes(e.key)) e.preventDefault(); };
        window.addEventListener('keydown', swallow, true);
        moving = true;
        try {
            await onMove(from, to);
        } finally {
            moving = false;
            window.removeEventListener('keydown', swallow, true);
        }
    };

    grip.addEventListener('keydown', e => {
        if (!MOVE_KEYS.includes(e.key) || e.ctrlKey || e.altKey || e.metaKey || e.shiftKey) return;
        e.preventDefault();
        if (stopDrag || moving) return;
        const rows = rowsWithGrip(row.parentElement);
        const from = rows.indexOf(row);
        const last = rows.length - 1;
        const to = e.key === 'Home' ? 0 : e.key === 'End' ? last
            : Math.max(0, Math.min(last, from + (e.key === 'ArrowUp' ? -1 : 1)));
        if (to !== from) commit(from, to);
    });

    grip.addEventListener('pointerdown', e => {
        if (e.button !== 0 || stopDrag || moving) return;
        e.preventDefault();
        grip.focus({preventScroll: true});
        dragRow(grip, row, e, commit);
    });
    return grip;
}

function dragRow(grip, row, down, commit) {
    const rows = rowsWithGrip(row.parentElement);
    const from = rows.indexOf(row);
    const boxes = rows.map(r => {
        const rect = r.getBoundingClientRect();
        return {top: rect.top + window.scrollY, bottom: rect.bottom + window.scrollY};
    });
    const own = boxes[from];
    const height = own.bottom - own.top;
    const highest = boxes[0].top - own.top;
    const lowest = boxes[boxes.length - 1].bottom - own.bottom;
    const startY = down.clientY + window.scrollY;
    let pointerY = down.clientY;
    let to = from;
    let frame = 0;

    const place = () => {
        const shift = Math.max(highest, Math.min(lowest, pointerY + window.scrollY - startY));
        const middle = i => (boxes[i].top + boxes[i].bottom) / 2;
        to = from;
        while (to < rows.length - 1 && own.bottom + shift > middle(to + 1)) ++to;
        if (to === from) while (to > 0 && own.top + shift < middle(to - 1)) --to;
        rows.forEach((r, i) => {
            const by = i === from ? shift
                : i > from && i <= to ? -height
                : i < from && i >= to ? height : 0;
            r.style.transform = by ? `translateY(${by}px)` : '';
        });
        return shift;
    };
    const top = () => 36 + Math.max(...[...document.querySelectorAll('header, .input-contents')]
        .map(node => node.getBoundingClientRect().bottom));
    const scroll = () => {
        const shift = place();
        const over = pointerY < down.clientY ? Math.min(0, pointerY - top())
            : pointerY > down.clientY ? Math.max(0, pointerY - (window.innerHeight - 48)) : 0;
        if ((over < 0 && shift > highest) || (over > 0 && shift < lowest))
            window.scrollBy(0, Math.max(-16, Math.min(16, over / 4)));
        frame = requestAnimationFrame(scroll);
    };
    const clear = () => {
        for (const r of rows) r.style.transform = '';
        row.classList.remove('dragged');
        row.parentElement?.classList.remove('dragging');
    };
    const stop = () => {
        stopDrag = null;
        cancelAnimationFrame(frame);
        grip.removeEventListener('pointermove', onMove);
        grip.removeEventListener('pointerup', onUp);
        grip.removeEventListener('pointercancel', onLost);
        grip.removeEventListener('lostpointercapture', onLost);
        window.removeEventListener('keydown', onKey, true);
        if (grip.hasPointerCapture(down.pointerId)) grip.releasePointerCapture(down.pointerId);
    };
    const cancel = () => { stop(); clear(); };
    const onLost = e => { if (e.pointerId === down.pointerId) cancel(); };
    const onMove = e => { if (e.pointerId === down.pointerId) pointerY = e.clientY; };
    const onUp = async e => {
        if (e.pointerId !== down.pointerId) return;
        pointerY = e.clientY;
        place();
        stop();
        if (to === from) return clear();
        const rest = to > from ? boxes[to].bottom - own.bottom : boxes[to].top - own.top;
        row.style.transform = `translateY(${rest}px)`;
        await commit(from, to);
        clear();
    };
    const onKey = e => {
        if (e.key !== 'Escape') return;
        e.preventDefault();
        e.stopPropagation();
        cancel();
    };

    grip.setPointerCapture(down.pointerId);
    grip.addEventListener('pointermove', onMove);
    grip.addEventListener('pointerup', onUp);
    grip.addEventListener('pointercancel', onLost);
    grip.addEventListener('lostpointercapture', onLost);
    window.addEventListener('keydown', onKey, true);
    row.classList.add('dragged');
    row.parentElement.classList.add('dragging');
    stopDrag = cancel;
    frame = requestAnimationFrame(scroll);
}

function moved(list, from, to) {
    const result = list.slice();
    result.splice(to, 0, ...result.splice(from, 1));
    return result;
}

const menuRows = group => [...el.main.querySelectorAll(`.menu-part[data-group="${group}"] .binding:not(.adding)`)];
const menuAdder = group => el.main.querySelector(`.menu-part[data-group="${group}"] .adding`);

function menuRow(table, entry, index, searching) {
    const words = state.menus.strings;
    const names = table.entries.map(e => e.name);
    const row = document.createElement('div');
    row.className = 'binding';
    const separator = entry.name === 'Separator';
    if (separator) row.classList.add('separator');
    if (entry.mark) {
        row.classList.add('changed');
        row.title = words[entry.mark];
    }
    if (!entry.known) row.title = words.unknown;

    if (state.inputEditing && !searching) {
        const name = separator ? words.separator : entry.label || entry.name;
        const grip = gripButton(row, name, words.move, async (from, to) => {
            const at = await writeMenu(table, moved(names, from, to)) ? to : from;
            const part = [...el.main.querySelectorAll('.menu-part')].find(p => p.dataset.group === table.group);
            focusGrip(part && part.querySelector('.menu-items'), at);
        });
        grip.disabled = names.length < 2;
        row.appendChild(grip);
    }

    if (state.inputEditing && !separator) {
        const select = actionSelect(table, entry.name);
        select.addEventListener('change', async () => {
            const changed = names.slice();
            changed[index] = select.value;
            const at = menuRows(table.group).indexOf(row);
            await writeMenu(table, changed);
            const now = menuRows(table.group)[at];
            refocus(now && now.querySelector('button.action'));
        });
        row.appendChild(select);
    } else {
        const label = document.createElement('span');
        label.className = state.inputEditing ? 'action rule' : 'does';
        if (separator) {
            label.appendChild(document.createElement('hr'));
            label.title = row.title ? `${words.separator}: ${row.title}` : words.separator;
        } else {
            label.textContent = entry.label || entry.name;
        }
        row.appendChild(label);
    }

    if (state.inputEditing) {
        const remove = menuButton('remove', '×', state.inputs.strings.remove, async () => {
            const at = menuRows(table.group).indexOf(row);
            await writeMenu(table, names.filter((_, i) => i !== index));
            refocusRemoval(menuRows(table.group), at, menuAdder(table.group));
        });
        row.appendChild(remove);
    }
    return row;
}

function menuAddRow(table) {
    const words = state.menus.strings;
    const names = table.entries.map(e => e.name);
    const row = document.createElement('div');
    row.className = 'binding adding';
    const select = actionSelect(table, '');
    select.textContent = state.inputs.strings.add;
    const add = async (name, button) => {
        await writeMenu(table, names.concat([name]));
        const adder = menuAdder(table.group);
        refocus(adder && adder.querySelector(button));
    };
    select.addEventListener('change', () => add(select.value, '.action'));
    const separator = menuButton('arrow', words.addSeparator, words.addSeparator, () => add('Separator', '.arrow'));
    row.append(select, separator);
    return row;
}

function menuSection(table, query) {
    const indexed = table.entries.map((entry, index) => ({entry, index}));
    const shown = indexed.filter(({entry}) => entry.name !== 'Separator' && menuMatches(table, entry, query));
    if (query && !shown.length) return null;

    const section = document.createElement('div');
    section.className = 'menu-part';
    section.dataset.group = table.group;

    const head = document.createElement('div');
    head.className = 'input-head';
    const title = document.createElement('h4');
    title.textContent = state.menus.strings[table.part] || table.label;
    head.appendChild(title);
    section.appendChild(head);

    if (table.hint && table.part !== 'items') {
        const hint = document.createElement('p');
        hint.className = 'hint';
        hint.textContent = table.hint;
        section.appendChild(hint);
    }

    const list = document.createElement('div');
    list.className = 'bindings menu-items';
    for (const {entry, index} of (query ? shown : indexed)) list.appendChild(menuRow(table, entry, index, !!query));
    if (!table.entries.length) {
        const empty = document.createElement('p');
        empty.className = 'hint';
        empty.textContent = state.menus.strings.empty;
        list.appendChild(empty);
    }
    if (state.inputEditing && !query) list.appendChild(menuAddRow(table));
    section.appendChild(list);
    if (!query) appendDifferences(section, table);
    return {section, count: shown.length};
}

function menuGroup(first) {
    const section = document.createElement('section');
    section.className = 'input-table menu-table';
    section.dataset.group = first.menu;
    const head = document.createElement('div');
    head.className = 'input-head';
    const title = document.createElement('h3');
    title.textContent = first.menuLabel;
    const words = state.inputs.strings;
    const changed = state.menus.tables.filter(table => table.menu === first.menu && table.changed);
    if (changed.length) {
        const badge = document.createElement('span');
        badge.className = 'restart';
        badge.textContent = words.changed;
        title.appendChild(badge);
    }
    head.appendChild(title);
    if (state.inputEditing && changed.length) {
        const reset = document.createElement('button');
        reset.type = 'button';
        reset.className = 'reset visible';
        reset.textContent = words.resetTable;
        reset.addEventListener('click', () => resetMenu(changed));
        head.appendChild(reset);
    }
    section.appendChild(head);
    if (first.menuHint) {
        const hint = document.createElement('p');
        hint.className = 'hint';
        hint.textContent = first.menuHint;
        section.appendChild(hint);
    }
    return section;
}

function renderMenus(query, searching, label) {
    let shown = 0;
    const sections = [];
    let group = null;
    for (const table of state.menus.tables) {
        const drawn = menuSection(table, query);
        if (!drawn) continue;
        if (!group || group.dataset.group !== table.menu) {
            group = menuGroup(table);
            sections.push(group);
        }
        group.appendChild(drawn.section);
        shown += drawn.count;
    }
    if (!sections.length) return 0;

    if (searching) {
        const heading = document.createElement('section');
        const h2 = document.createElement('h2');
        h2.textContent = label;
        heading.appendChild(h2);
        el.main.appendChild(heading);
    }
    const toolbar = inputToolbar(state.menus.strings.menus);
    el.main.appendChild(toolbar);
    const contents = sections.length > 1 ? inputContents(sections) : null;
    if (contents) el.main.appendChild(contents);
    const blocks = document.createElement('section');
    blocks.className = 'menu-blocks';
    blocks.append(...sections);
    el.main.appendChild(blocks);
    if (contents && !searching) watchPins(contents);
    watchFloatingToggle(toolbar);
    if (state.inputBusy) holdInputs();
    return Math.max(shown, 1);
}

async function refreshMenus() {
    try {
        state.menus = await api('menus');
        render();
    } catch (e) {
    }
}

let engineQueue = Promise.resolve();

function sendEngine(endpoint, body) {
    const sent = engineQueue.then(async () => {
        const words = state.engines.strings;
        try {
            const reply = await api(endpoint, body());
            if (reply.error) {
                toast(words[reply.error] || state.strings.failed);
                return null;
            }
            state.engines = reply;
            toast(state.strings.saved);
            return reply;
        } catch (e) {
            toast(state.strings.failed);
            return null;
        }
    });
    engineQueue = sent;
    return sent;
}

async function sendAndDrawEngines(endpoint, body) {
    const section = el.main.querySelector('.engines');
    const focused = document.activeElement;
    section.inert = true;
    const reply = await sendEngine(endpoint, body);
    if (reply) {
        render();
    } else {
        section.inert = false;
        focused.focus();
    }
    return reply;
}

function engineBox(value, title) {
    const box = document.createElement('input');
    box.type = 'text';
    box.spellcheck = false;
    box.value = value;
    box.placeholder = title;
    box.setAttribute('aria-label', title);
    return box;
}

const engineRows = () => [...el.main.querySelectorAll('.engine:not(.head):not(.adding)')];

function engineRow(entry, searching) {
    const words = state.engines.strings;
    const row = document.createElement('div');
    row.className = 'engine';
    let held = entry;

    const primary = document.createElement('input');
    primary.type = 'radio';
    primary.name = 'primary-engine';
    primary.defaultChecked = entry.primary;
    primary.title = words.primary;
    primary.setAttribute('aria-label', words.primary + ': ' + entry.name);
    primary.addEventListener('change', async () => {
        const reply = await sendEngine('engine-primary', () => ({name: held.name}));
        for (const other of row.parentElement.querySelectorAll('input[type="radio"]')) {
            if (reply) other.defaultChecked = other === primary;
            else other.checked = other.defaultChecked;
        }
    });

    const name = engineBox(entry.name, words.name);
    const url = engineBox(entry.url, words.url);
    const save = async (box, field) => {
        const typed = box.value;
        const reply = await sendEngine('engine-set', () => (
            {from: held.name, [field]: typed}));
        box.classList.toggle('invalid', !reply);
        if (!reply) return;
        held = reply.engines.find(e => e.name === reply.name) || held;
        if (box.value === typed) box.value = held[field];
    };
    name.addEventListener('change', () => save(name, 'name'));
    url.addEventListener('change', () => save(url, 'url'));

    const remove = menuButton('remove', '×', words.remove, async () => {
        const at = engineRows().indexOf(row);
        if (await sendAndDrawEngines('engine-remove', () => ({name: held.name})))
            refocusRemoval(engineRows(), at, el.main.querySelector('.engine.adding'));
    });
    remove.disabled = state.engines.engines.length < 2;

    let grip = document.createElement('span');
    if (!searching) {
        grip = gripButton(row, entry.name, words.move, async (from, to) => {
            const reply = await sendAndDrawEngines('engine-move', () => ({name: held.name, step: to - from}));
            if (reply) focusGrip(el.main.querySelector('.engines .card'), reply.engines.findIndex(e => e.name === held.name));
        });
        grip.disabled = state.engines.engines.length < 2;
    }
    row.append(grip, primary, name, url, remove);
    return row;
}

let engineDraft = {name: '', url: ''};

function engineAddRow() {
    const words = state.engines.strings;
    const row = document.createElement('div');
    row.className = 'engine adding';
    const name = engineBox(engineDraft.name, words.name);
    const url = engineBox(engineDraft.url, words.url);
    const keep = () => { engineDraft = {name: name.value, url: url.value}; };
    name.addEventListener('input', keep);
    url.addEventListener('input', keep);
    const add = async () => {
        engineDraft = {name: '', url: ''};
        const reply = await sendAndDrawEngines('engine-set', () => ({from: '', name: name.value, url: url.value}));
        if (reply) refocus(el.main.querySelector('.engine.adding input'));
        else keep();
    };
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'browse';
    button.textContent = words.add;
    button.addEventListener('click', add);
    for (const box of [name, url])
        box.addEventListener('keydown', e => {
            if (e.key === 'Enter' && !e.isComposing) add();
        });
    row.append(document.createElement('span'), document.createElement('span'), name, url, button);
    return row;
}

function renderEngines(query, searching, label) {
    const data = state.engines;
    if (!data) return 0;
    const entries = data.engines.filter(entry => {
        const haystack = (entry.name + ' ' + entry.url + ' ' + label).toLowerCase();
        return query.split(/\s+/).every(word => haystack.includes(word));
    });
    if (searching && !entries.length) return 0;

    const words = data.strings;
    const section = document.createElement('section');
    section.className = 'engines';
    const heading = document.createElement(searching ? 'h2' : 'h3');
    if (!searching) heading.className = 'group';
    heading.textContent = label;
    section.appendChild(heading);
    section.appendChild(noticeLine(words.about));

    const card = document.createElement('div');
    card.className = 'card';
    const head = document.createElement('div');
    head.className = 'engine head';
    for (const text of ['', words.primary, words.name, words.url, '']) {
        const cell = document.createElement('span');
        cell.textContent = text;
        head.appendChild(cell);
    }
    card.appendChild(head);
    for (const entry of entries) card.appendChild(engineRow(entry, searching));
    if (!searching) card.appendChild(engineAddRow());
    section.appendChild(card);
    el.main.appendChild(section);
    return entries.length;
}

async function refreshEngines() {
    const writing = () => !!document.activeElement.closest('.engine input[type="text"]');
    if (writing()) return;
    const asked = engineQueue.then(async () => {
        try {
            state.engines = await api('engines');
            return true;
        } catch (e) {
            return false;
        }
    });
    engineQueue = asked;
    if (await asked && engineQueue === asked && !writing()) render();
}

const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));

function shownOrigin(origin) {
    return origin.replace(/^(https:\/\/.*):443$/, '$1').replace(/^(http:\/\/.*):80$/, '$1');
}

async function refreshPasswords() {
    try {
        state.passwords = await api('passwords');
        render();
    } catch (e) {
    }
}

async function settlePasswords() {
    for (let i = 0; i < 40; i++) {
        await sleep(i ? 500 : 150);
        try {
            state.passwords = await api('passwords');
        } catch (e) {
            break;
        }
        if (!state.passwords.pending) break;
    }
    render();
}

function sameEntry(a, b) {
    return a.space === b.space && a.origin === b.origin && a.username === b.username;
}

async function removePassword(entry, button) {
    const words = state.passwords.strings;
    button.disabled = true;
    button.textContent = words.removing;
    try {
        await api('passwords-remove', entry);
    } catch (e) {
        toast(words.removeFailed);
        render();
        return;
    }
    await settlePasswords();
    if (state.passwords.entries.some(e => sameEntry(e, entry))) toast(words.removeFailed);
}

async function removeNeverSite(entry, button) {
    const words = state.passwords.strings;
    button.disabled = true;
    try {
        await api('passwords-never-remove', {space: entry.space, origin: entry.origin});
    } catch (e) {
        toast(words.removeFailed);
    }
    await sleep(150);
    await refreshPasswords();
    if ((state.passwords.never || []).some(e => e.space === entry.space && e.origin === entry.origin))
        toast(words.removeFailed);
}

async function removeAllPasswords() {
    const words = state.passwords.strings;
    if (!window.confirm(words.confirmAll)) return;
    try {
        await api('passwords-remove-all', {});
    } catch (e) {
        toast(words.removeFailed);
        return;
    }
    await settlePasswords();
}

function passwordMatches(entry, query, label) {
    if (!query) return true;
    const haystack = (entry.origin + ' ' + (entry.username || '') + ' ' + label).toLowerCase();
    return query.split(/\s+/).every(word => haystack.includes(word));
}

function renderPasswords(query, searching, label) {
    const data = state.passwords;
    if (!data) return 0;
    const words = data.strings;
    const entries = data.entries.filter(e => passwordMatches(e, query, label));
    const neverFound = (data.never || []).some(e => passwordMatches(e, query, label));
    if (searching && !entries.length && !neverFound) return 0;

    const section = document.createElement('section');
    if (searching) {
        const heading = document.createElement('h2');
        heading.textContent = label;
        section.appendChild(heading);
    }

    if (!searching) {
        const heading = document.createElement('h3');
        heading.className = 'group';
        heading.textContent = label;
        section.appendChild(heading);
    }

    const notes = [];
    if (!data.available) notes.push(words.unavailable);
    if (!searching && data.available && !data.entries.length) notes.push(words.none);
    for (const note of notes) section.appendChild(noticeLine(note));

    const spaces = new Set(data.entries.map(e => e.space));
    for (const entry of entries) {
        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        const site = document.createElement('span');
        site.className = 'label';
        site.textContent = shownOrigin(entry.origin);
        text.appendChild(site);
        const who = document.createElement('span');
        who.className = 'hint';
        who.textContent = (entry.username || words.noUsername) +
            (spaces.size > 1 ? '  (' + words.space + ': ' + entry.space + ')' : '');
        text.appendChild(who);
        row.appendChild(text);

        const holder = document.createElement('div');
        holder.className = 'control';
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'browse';
        button.textContent = words.remove;
        button.addEventListener('click', () => removePassword(entry, button));
        holder.appendChild(button);
        row.appendChild(holder);
        section.appendChild(row);
    }

    const never = (data.never || []).filter(e => passwordMatches(e, query, label));
    if (never.length) {
        const heading = document.createElement('h3');
        heading.className = 'group';
        heading.textContent = words.neverHeading;
        section.appendChild(heading);
        if (!searching) section.appendChild(noticeLine(words.neverAbout));
        const neverSpaces = new Set(data.never.map(e => e.space));
        for (const entry of never) {
            const row = document.createElement('div');
            row.className = 'row';
            const text = document.createElement('div');
            text.className = 'text';
            const site = document.createElement('span');
            site.className = 'label';
            site.textContent = shownOrigin(entry.origin);
            text.appendChild(site);
            if (neverSpaces.size > 1) {
                const where = document.createElement('span');
                where.className = 'hint';
                where.textContent = words.space + ': ' + entry.space;
                text.appendChild(where);
            }
            row.appendChild(text);
            const holder = document.createElement('div');
            holder.className = 'control';
            const button = document.createElement('button');
            button.type = 'button';
            button.className = 'browse';
            button.textContent = words.remove;
            button.addEventListener('click', () => removeNeverSite(entry, button));
            holder.appendChild(button);
            row.appendChild(holder);
            section.appendChild(row);
        }
    }

    if (!searching && (data.edge || data.entries.length)) {
        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        if (data.edge) {
            const hint = document.createElement('span');
            hint.className = 'hint';
            hint.textContent = words.edge;
            text.appendChild(hint);
        }
        row.appendChild(text);
        const holder = document.createElement('div');
        holder.className = 'control';
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'browse';
        button.textContent = words.removeAll;
        button.addEventListener('click', removeAllPasswords);
        holder.appendChild(button);
        row.appendChild(holder);
        section.appendChild(row);
    }

    el.main.appendChild(section);
    return Math.max(entries.length, 1);
}

async function refreshProfiles() {
    try {
        state.profiles = await api('profiles');
        render();
    } catch (e) {
    }
}

function shownBytes(bytes) {
    if (bytes >= 1024 * 1024 * 1024) return (bytes / (1024 * 1024 * 1024)).toFixed(1) + ' GB';
    if (bytes >= 1024 * 1024) return (bytes / (1024 * 1024)).toFixed(1) + ' MB';
    if (bytes >= 1024) return Math.round(bytes / 1024) + ' KB';
    return bytes + ' B';
}

async function removeProfile(entry, button) {
    const words = state.profiles.strings;
    const question = entry.name ? words.confirm.replace('%1', entry.name) : words.confirmNoName;
    if (!window.confirm(question)) return;
    button.disabled = true;
    button.textContent = words.removing;
    let answer = null;
    try {
        answer = await api('profiles-remove', {id: entry.id});
    } catch (e) {
        answer = null;
    }
    if (!answer || answer.error) {
        toast(words.removeFailed);
        render();
        return;
    }
    await settleProfiles();
}

async function removeAllProfiles(count) {
    const words = state.profiles.strings;
    if (!window.confirm(words.confirmAll.replace('%1', count))) return;
    let answer = null;
    try {
        answer = await api('profiles-remove-all', {});
    } catch (e) {
        answer = null;
    }
    if (!answer || answer.error) {
        toast(words.removeFailed);
        render();
        return;
    }
    await settleProfiles();
}

async function settleProfiles() {
    for (let i = 0; ; i++) {
        await sleep(i ? 1000 : 150);
        try {
            state.profiles = await api('profiles');
        } catch (e) {
            break;
        }
        render();
        if (!state.profiles.removing) break;
    }
}

function renderProfiles(query, searching, label) {
    const data = state.profiles;
    if (!data) return 0;
    const words = data.strings;
    const rows = data.rows.filter(r => {
        if (!query) return true;
        const haystack = (r.name + ' ' + r.id + ' ' + label).toLowerCase();
        return query.split(/\s+/).every(word => haystack.includes(word));
    });
    if (searching && !rows.length) return 0;

    const section = document.createElement('section');
    const heading = document.createElement(searching ? 'h2' : 'h3');
    if (!searching) heading.className = 'group';
    heading.textContent = label;
    section.appendChild(heading);
    if (!searching && !data.rows.length) section.appendChild(noticeLine(words.none));

    for (const entry of rows) {
        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        const title = document.createElement('span');
        title.className = 'label';
        title.textContent = entry.name || entry.id;
        text.appendChild(title);
        const state_ = document.createElement('span');
        state_.className = 'hint';
        const parts = entry.folders.map(f => f.kind + ' ' + shownBytes(f.bytes)).join(', ');
        const said = entry.role ? words[entry.role] : entry.used ? words.used : entry.held ? words.held : words.unused;
        state_.textContent = said +
            ' / ' + shownBytes(entry.bytes) + (parts ? ' (' + parts + ')' : '') +
            (entry.modified ? ' / ' + entry.modified.replace('T', ' ') : '');
        text.appendChild(state_);
        if (!entry.name) {
            const warn = document.createElement('span');
            warn.className = 'hint note';
            warn.textContent = words.noName;
            text.appendChild(warn);
        }
        row.appendChild(text);
        if (!entry.used && !entry.held) {
            const holder = document.createElement('div');
            holder.className = 'control';
            const button = document.createElement('button');
            button.type = 'button';
            button.className = 'browse';
            button.textContent = data.removing ? words.removing : words.remove;
            button.disabled = !!data.removing;
            button.addEventListener('click', () => removeProfile(entry, button));
            holder.appendChild(button);
            row.appendChild(holder);
        }
        section.appendChild(row);
    }

    const free = data.rows.filter(r => !r.used && !r.held).length;
    if (!searching && free) {
        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        const hint = document.createElement('span');
        hint.className = 'hint';
        hint.textContent = words.allHint.replace('%1', free);
        text.appendChild(hint);
        row.appendChild(text);
        const holder = document.createElement('div');
        holder.className = 'control';
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'browse';
        button.textContent = data.removing ? words.removing : words.removeAll;
        button.disabled = !!data.removing;
        button.addEventListener('click', () => removeAllProfiles(free));
        holder.appendChild(button);
        row.appendChild(holder);
        section.appendChild(row);
    }
    el.main.appendChild(section);
    return Math.max(rows.length, searching ? 0 : 1);
}

async function refreshPermissions() {
    try {
        state.permissions = await api('permissions');
        render();
    } catch (e) {
    }
}

async function changePermission(endpoint, body) {
    try {
        const reply = await api(endpoint, body);
        if (reply && reply.error) toast(state.permissions.strings.failed);
    } catch (e) {
        toast(state.permissions.strings.failed);
    }
    await sleep(150);
    await refreshPermissions();
}

async function removeSitePermissions(origin) {
    const entries = state.permissions.entries.filter(e => e.origin === origin);
    try {
        let refused = false;
        for (const entry of entries) {
            const reply = await api('permissions-remove', {origin: entry.origin, kind: entry.kind});
            if (reply && reply.error) refused = true;
        }
        if (refused) toast(state.permissions.strings.failed);
    } catch (e) {
        toast(state.permissions.strings.failed);
    }
    await sleep(150);
    await refreshPermissions();
}

function permissionButton(text, action) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'browse';
    button.textContent = text;
    button.addEventListener('click', () => {
        if (action() !== false) button.disabled = true;
    });
    return button;
}

function kindLabel(data, kind) {
    return Object.hasOwn(data.labels, kind) ? data.labels[kind] : '';
}

function permissionMatches(entry, query, label) {
    if (!query) return true;
    const data = state.permissions;
    const haystack = (entry.origin + ' ' + (entry.name || '') + ' ' +
                      (kindLabel(data, entry.kind) || entry.kind) + ' ' +
                      data.strings[entry.state] + ' ' + label).toLowerCase();
    return query.split(/\s+/).every(word => haystack.includes(word));
}

function permissionAddCard(data) {
    const words = data.strings;
    const fragment = document.createDocumentFragment();
    const heading = document.createElement('h3');
    heading.className = 'group';
    heading.textContent = words.addHeading;
    fragment.appendChild(heading);
    const card = document.createElement('div');
    card.className = 'card';
    const row = document.createElement('div');
    row.className = 'row';
    const site = document.createElement('input');
    site.type = 'text';
    site.className = 'text';
    site.placeholder = words.addSite;
    site.setAttribute('aria-label', words.addSite);
    site.spellcheck = false;
    row.appendChild(site);
    const holder = document.createElement('div');
    holder.className = 'control';
    const kind = document.createElement('select');
    const groups = {};
    for (const name of data.kinds || Object.keys(data.labels)) {
        const option = document.createElement('option');
        option.value = name;
        option.textContent = data.labels[name];
        const scope = Object.hasOwn(data.scopes, name) ? data.scopes[name] : '';
        if (scope !== 'edge' && scope !== 'engine') {
            kind.appendChild(option);
            continue;
        }
        if (!groups[scope]) {
            groups[scope] = document.createElement('optgroup');
            groups[scope].label = scope === 'edge' ? words.edgeOnly : words.engineOnly;
            kind.appendChild(groups[scope]);
        }
        groups[scope].appendChild(option);
    }
    holder.appendChild(kind);
    const answer = document.createElement('select');
    for (const name of ['allow', 'block']) {
        const option = document.createElement('option');
        option.value = name;
        option.textContent = words[name];
        answer.appendChild(option);
    }
    holder.appendChild(answer);
    const add = async () => {
        if (!site.value.trim()) {
            toast(words.badSite);
            return;
        }
        try {
            const reply = await api('permissions-set', {site: site.value, kind: kind.value, state: answer.value});
            if (reply && reply.error) {
                toast(reply.error === 'no such site' ? words.badSite : words.failed);
                return;
            }
        } catch (e) {
            toast(words.failed);
            return;
        }
        await sleep(150);
        await refreshPermissions();
    };
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'browse';
    button.textContent = words.add;
    button.addEventListener('click', add);
    site.addEventListener('keydown', e => {
        if (e.key === 'Enter') add();
    });
    holder.appendChild(button);
    row.appendChild(holder);
    card.appendChild(row);
    fragment.appendChild(card);
    return fragment;
}

function renderPermissions(query, searching, label) {
    const data = state.permissions;
    if (!data) return 0;
    const words = data.strings;
    const entries = data.entries.filter(e => permissionMatches(e, query, label));
    if (searching && !entries.length) return 0;

    const section = document.createElement('section');
    if (searching) {
        const heading = document.createElement('h2');
        heading.textContent = label;
        section.appendChild(heading);
    } else {
        section.appendChild(noticeLine(data.entries.length ? words.about : words.none));
        section.appendChild(permissionAddCard(data));
    }

    let card = null;
    let origin = null;
    for (const entry of entries) {
        if (entry.origin !== origin) {
            origin = entry.origin;
            const heading = document.createElement('h3');
            heading.className = 'group';
            heading.textContent = entry.name ? entry.name + ' (' + origin + ')' : origin;
            section.appendChild(heading);
            card = document.createElement('div');
            card.className = 'card';
            section.appendChild(card);

            const own = data.entries.filter(e => e.origin === origin);
            if (!searching && own.length > 1) {
                const site = origin;
                card.dataset.removeSite = site;
            }
        }

        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        const what = document.createElement('span');
        what.className = 'label';
        what.textContent = kindLabel(data, entry.kind) || entry.kind;
        text.appendChild(what);
        const scope = Object.hasOwn(data.scopes, entry.kind) ? data.scopes[entry.kind] : '';
        if (scope === 'edge' || scope === 'engine') {
            const note = document.createElement('span');
            note.className = 'hint';
            note.textContent = scope === 'edge' ? words.edgeOnly : words.engineOnly;
            text.appendChild(note);
        }
        row.appendChild(text);

        const holder = document.createElement('div');
        holder.className = 'control';
        if (kindLabel(data, entry.kind)) {
            const select = document.createElement('select');
            for (const answer of ['allow', 'block']) {
                const option = document.createElement('option');
                option.value = answer;
                option.textContent = words[answer];
                select.appendChild(option);
            }
            select.value = entry.state;
            select.addEventListener('change', () =>
                changePermission('permissions-set', {origin: entry.origin, kind: entry.kind, state: select.value}));
            holder.appendChild(select);
        }
        holder.appendChild(permissionButton(words.remove, () =>
            changePermission('permissions-remove', {origin: entry.origin, kind: entry.kind})));
        row.appendChild(holder);
        card.appendChild(row);
    }

    for (const box of section.querySelectorAll('.card[data-remove-site]')) {
        const site = box.dataset.removeSite;
        const row = document.createElement('div');
        row.className = 'row';
        row.appendChild(Object.assign(document.createElement('div'), {className: 'text'}));
        const holder = document.createElement('div');
        holder.className = 'control';
        holder.appendChild(permissionButton(words.removeSite, () => removeSitePermissions(site)));
        row.appendChild(holder);
        box.appendChild(row);
    }

    if (!searching && data.entries.length) {
        const row = document.createElement('div');
        row.className = 'row';
        row.appendChild(Object.assign(document.createElement('div'), {className: 'text'}));
        const holder = document.createElement('div');
        holder.className = 'control';
        holder.appendChild(permissionButton(words.removeAll, () => {
            if (!window.confirm(words.confirmAll)) return false;
            changePermission('permissions-remove-all', {});
        }));
        row.appendChild(holder);
        section.appendChild(row);
    }

    el.main.appendChild(section);
    return Math.max(entries.length, 1);
}

let downloadsTimer = 0;

async function refreshDownloads() {
    clearTimeout(downloadsTimer);
    try {
        state.downloads = await api('downloads');
        render();
    } catch (e) {
    }
    if (state.current === 'downloads' && !state.query.trim() &&
        state.downloads && state.downloads.entries.some(e => e.state === 'running'))
        downloadsTimer = setTimeout(refreshDownloads, 1000);
}

async function downloadAction(endpoint, id) {
    try {
        await api(endpoint, {id: id});
    } catch (e) {
        toast(state.strings.failed);
    }
    refreshDownloads();
}

function size(bytes) {
    if (!(bytes > 0)) return '';
    const units = ['B', 'KB', 'MB', 'GB', 'TB'];
    let value = bytes, unit = 0;
    while (value >= 1024 && unit < units.length - 1) { value /= 1024; unit++; }
    return (unit ? value.toFixed(value < 10 ? 1 : 0) : value) + ' ' + units[unit];
}

function downloadMatches(entry, query, label) {
    if (!query) return true;
    const haystack = (entry.name + ' ' + entry.url + ' ' + label).toLowerCase();
    return query.split(/\s+/).every(word => haystack.includes(word));
}

function shortUrl(text) {
    let url;
    try { url = new URL(text); } catch (e) { return text; }
    let path = url.pathname;
    try { path = decodeURI(path); } catch (e) {}
    return (url.host || url.protocol) + path;
}

function urlTitle(text) {
    if (/^(?:https?|ftp):/i.test(text) || text.length <= 2048) return text;
    return text.slice(0, 2048) + '…';
}

function actionButton(text, handler) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'browse';
    button.textContent = text;
    button.addEventListener('click', handler);
    return button;
}

function renderDownloads(query, searching, label, headed) {
    const data = state.downloads;
    if (!data) return 0;
    const words = data.strings;
    const entries = data.entries.filter(e => downloadMatches(e, query, label));
    if (searching && !entries.length) return 0;

    const section = document.createElement('section');
    if (searching && !headed) {
        const heading = document.createElement('h2');
        heading.textContent = label;
        section.appendChild(heading);
    }

    if (headed || !searching) {
        const heading = document.createElement('h3');
        heading.className = 'group';
        heading.textContent = words.history;
        section.appendChild(heading);
    }
    if (!data.entries.length && !searching) section.appendChild(noticeLine(words.none));

    for (const entry of entries) {
        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        const name = document.createElement('span');
        name.className = 'label';
        name.textContent = entry.name;
        text.appendChild(name);

        const sizes = entry.state === 'running'
            ? size(entry.received) + (entry.total > 0 ? ' / ' + size(entry.total) : '')
            : size(entry.state === 'completed' && entry.total > 0 ? entry.total : entry.received);
        const parts = [words[entry.state] || entry.state];
        if (sizes) parts.push(sizes);
        if (entry.state !== 'running' && !entry.exists) parts.push(words.missing);
        const status = document.createElement('span');
        status.className = 'hint';
        if (entry.state === 'failed' || entry.state === 'interrupted')
            status.classList.add('failed');
        status.textContent = parts.join('  ·  ');
        text.appendChild(status);

        if (entry.url) {
            const from = document.createElement('span');
            from.className = 'hint from';
            from.textContent = shortUrl(entry.url);
            from.title = urlTitle(entry.url);
            text.appendChild(from);
        }
        row.appendChild(text);

        const holder = document.createElement('div');
        holder.className = 'control';
        if (entry.hasSource)
            holder.appendChild(actionButton(words.source,
                () => downloadAction('downloads-source', entry.id)));
        if (entry.state === 'running') {
            holder.appendChild(actionButton(words.cancel,
                () => downloadAction('downloads-cancel', entry.id)));
        } else {
            if (entry.canOpen)
                holder.appendChild(actionButton(words.open,
                    () => downloadAction('downloads-open', entry.id)));
            if (entry.exists)
                holder.appendChild(actionButton(words.show,
                    () => downloadAction('downloads-show', entry.id)));
            holder.appendChild(actionButton(words.remove,
                () => downloadAction('downloads-remove', entry.id)));
        }
        row.appendChild(holder);
        section.appendChild(row);
    }

    if (!searching && data.entries.some(e => e.state !== 'running')) {
        const row = document.createElement('div');
        row.className = 'row';
        const text = document.createElement('div');
        text.className = 'text';
        row.appendChild(text);
        const holder = document.createElement('div');
        holder.className = 'control';
        holder.appendChild(actionButton(words.clear,
            () => downloadAction('downloads-clear', 0)));
        row.appendChild(holder);
        section.appendChild(row);
    }

    el.main.appendChild(section);
    return Math.max(entries.length, 1);
}

let directoryLoading = false;

async function refreshDirectory(id) {
    if (directoryLoading) return;
    directoryLoading = true;
    try {
        const query = id ? 'directory?node=' + encodeURIComponent(id) : 'directory';
        const data = await api(query);
        if (data.fallback && state.directory) toast(data.strings.gone);
        state.directory = data;
        state.directoryId = data.current || null;
        render();
    } catch (e) {
    } finally {
        directoryLoading = false;
    }
}

function directoryTokenState(tokens, sw) {
    const on = new RegExp('^' + sw.pattern + '$');
    const off = new RegExp('^!' + sw.pattern + '$');
    let st = -1;
    if (tokens.some(t => off.test(t))) st = 0;
    else if (tokens.some(t => on.test(t))) st = 1;
    return (sw.inverted && st !== -1) ? 1 - st : st;
}

function directoryUnclaimed(tokens) {
    return tokens.filter(t =>
        !state.directory.switches.some(sw =>
            new RegExp('^!?' + sw.pattern + '$').test(t)));
}

function directoryRow(labelText, control, hintText) {
    const row = document.createElement('div');
    row.className = 'row' + (control.type === 'text' ? ' wide' : '');
    const text = document.createElement('div');
    text.className = 'text';
    const label = document.createElement('span');
    label.className = 'label';
    label.textContent = labelText;
    text.appendChild(label);
    if (hintText) {
        const hint = document.createElement('span');
        hint.className = 'hint';
        hint.textContent = hintText;
        text.appendChild(hint);
    }
    row.appendChild(text);
    const holder = document.createElement('div');
    holder.className = 'control';
    holder.appendChild(control);
    row.appendChild(holder);
    return row;
}

function directoryCard(node, depth, current) {
    const data = state.directory;
    const strings = data.strings;

    const card = document.createElement('div');
    card.className = 'dir';
    card.style.setProperty('--depth', depth);

    const head = document.createElement('div');
    head.className = 'head';
    const profile = document.createElement('span');
    profile.className = 'profile';
    profile.textContent = strings.profile + ' ' + node.profile;

    if (node.root) {
        const name = document.createElement('strong');
        name.textContent = node.name;
        head.appendChild(name);
        head.appendChild(profile);
        card.appendChild(head);
        const note = document.createElement('p');
        note.className = 'note';
        note.textContent = strings.rootLocked;
        card.appendChild(note);
        return card;
    }

    const controls = [];
    const name = document.createElement('input');
    name.type = 'text';
    name.spellcheck = false;
    name.value = node.name;
    name.setAttribute('aria-label', strings.name);
    head.appendChild(name);
    head.appendChild(profile);
    if (!current) {
        const show = document.createElement('button');
        show.type = 'button';
        show.className = 'browse';
        show.textContent = strings.showThis;
        show.addEventListener('click', () => refreshDirectory(node.id));
        head.appendChild(show);
    }
    card.appendChild(head);

    for (const sw of data.switches) {
        const st = directoryTokenState(node.tokens, sw);
        const inherited = (node.inherited && sw.key in node.inherited)
            ? node.inherited[sw.key] : -1;
        const settled = inherited !== -1 ? inherited
            : (typeof sw.absence === 'number' ? sw.absence : -1);
        let control;
        let borrowed = false;
        if (sw.off) {
            control = document.createElement('select');
            const dflt = strings.stateDefault.replace('%1',
                settled === 1 ? strings.stateOn : strings.stateOff);
            for (const [value, label] of [['default', dflt],
                                          ['on', strings.stateOn],
                                          ['off', strings.stateOff]]) {
                const option = document.createElement('option');
                option.value = value;
                option.textContent = label;
                control.appendChild(option);
            }
            control.value = st === 1 ? 'on' : st === 0 ? 'off' : 'default';
        } else {
            control = document.createElement('input');
            control.type = 'checkbox';
            borrowed = st === -1 && settled === 1;
            control.checked = st === 1 || borrowed;
            control.disabled = borrowed;
        }
        const unread = (node.unread || []).includes(sw.key);
        if (sw.blocked || unread) control.disabled = true;
        controls.push({sw: sw, node: control, borrowed: borrowed, unread: unread});
        const row = directoryRow(sw.label, control, unread ? '' : sw.hint);
        if (sw.blocked || unread) row.classList.add('inapplicable');
        if (unread) {
            const note = document.createElement('span');
            note.className = 'hint note';
            note.textContent = node.unreadNote;
            row.querySelector('.text').appendChild(note);
        }
        card.appendChild(row);
    }

    const id = controls.find(c => c.sw.key === 'id');
    if (id) {
        const follow = () => {
            if (!id.node.checked)
                id.node.disabled = id.borrowed || id.unread || name.value.trim() === '';
        };
        follow();
        name.addEventListener('input', follow);
    }

    let kind = null;
    if (data.kinds && data.kinds.length) {
        kind = document.createElement('select');
        for (const word of [''].concat(data.kinds)) {
            const option = document.createElement('option');
            option.value = word;
            option.textContent = word ||
                strings.stateDefault.replace('%1', node.inheritedKind || '-');
            kind.appendChild(option);
        }
        kind.value = node.kind || '';
        card.appendChild(directoryRow(strings.viewKind, kind));
    }
    const unclaimed = directoryUnclaimed(node.tokens);
    const claimed = node.kindToken ? unclaimed.indexOf(node.kindToken) : -1;
    if (claimed !== -1) unclaimed.splice(claimed, 1);

    const extra = document.createElement('input');
    extra.type = 'text';
    extra.spellcheck = false;
    extra.value = unclaimed.join('; ');
    card.appendChild(directoryRow(strings.otherTokens, extra, strings.otherTokensHint));

    const agents = document.createElement('p');
    agents.className = 'agents';
    agents.textContent = strings.userAgentNames + '\n ' + data.useragents.join(', ');
    card.appendChild(agents);

    const warning = document.createElement('p');
    warning.className = 'warning';
    warning.textContent = strings.userAgentWarning;
    card.appendChild(warning);

    const submit = async () => {
        const tokens = [];
        for (const {sw, node: control, borrowed} of controls) {
            if (sw.off) {
                if (control.value === 'on') tokens.push(sw.on);
                else if (control.value === 'off') tokens.push(sw.off);
            } else if (control.checked && !borrowed) {
                tokens.push(sw.on);
            }
        }
        const aboutKind = data.kindPattern
            ? new RegExp('^!?(?:' + data.kindPattern + ')$') : null;
        const chosen = kind ? kind.value : '';
        const rechosen = kind !== null && chosen !== (node.kind || '');
        const free = [];
        for (const token of extra.value.split(';')) {
            const trimmed = token.trim();
            if (trimmed === '') continue;
            if (rechosen && aboutKind && aboutKind.test(trimmed)) continue;
            free.push(trimmed);
        }
        if (!rechosen && node.kindToken)
            free.splice(claimed === -1 ? 0 : Math.min(claimed, free.length), 0, node.kindToken);
        else if (chosen)
            free.unshift(chosen);
        tokens.push(...free);
        try {
            const reply = await api('directory-set',
                {node: node.id, name: name.value.trim(), tokens: tokens});
            if (reply.error) throw new Error(reply.error);
            await refreshDirectory(state.directoryId);
            toast(reply.followed
                  ? strings.followed.replace('%1', reply.followed)
                  : strings.saved);
        } catch (e) {
            card.classList.add('invalid');
            toast(strings.failed);
        }
    };
    name.addEventListener('change', submit);
    extra.addEventListener('change', submit);
    if (kind) kind.addEventListener('change', submit);
    for (const {node: control} of controls) control.addEventListener('change', submit);

    return card;
}

function toggleAnimated(details, summary) {
    const opening = !details.open || details.dataset.closing === '1';
    const from = details.getBoundingClientRect().height;
    details.getAnimations().forEach(a => a.cancel());
    delete details.dataset.closing;
    if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) {
        details.open = opening;
        return;
    }
    details.open = true;
    const style = getComputedStyle(details);
    const border = parseFloat(style.borderTopWidth)
        + parseFloat(style.borderBottomWidth);
    const to = opening ? details.getBoundingClientRect().height
        : summary.getBoundingClientRect().height + border;
    if (!opening) details.dataset.closing = '1';
    const animation = details.animate(
        { height: [from + 'px', to + 'px'] },
        { duration: Math.min(300, 150 + Math.abs(to - from) / 4),
          easing: 'ease-in-out' });
    animation.onfinish = () => {
        if (details.dataset.closing === '1') {
            delete details.dataset.closing;
            details.open = false;
        }
    };
}

function renderDirectory() {
    const data = state.directory;
    if (!data) return 0;
    const strings = data.strings;
    const section = document.createElement('section');
    const panel = document.createElement('div');
    panel.className = 'directory-panel';
    section.appendChild(panel);

    if (data.tree && data.tree.length) {
        const outline = document.createElement('details');
        outline.className = 'dir-tree';
        outline.open = state.directoryTreeOpen || data.tree.length === 1;
        outline.addEventListener('toggle', () => { state.directoryTreeOpen = outline.open; });
        const heading = document.createElement('summary');
        heading.textContent = strings.tree;
        outline.appendChild(heading);
        heading.addEventListener('click', e => {
            e.preventDefault();
            toggleAnimated(outline, heading);
        });
        const list = document.createElement('nav');
        list.className = 'dir-tree-list';
        list.setAttribute('aria-label', strings.tree);
        if (state.directoryTreeHeight) list.style.height = state.directoryTreeHeight;
        new ResizeObserver(() => {
            if (outline.open && list.style.height) state.directoryTreeHeight = list.style.height;
        }).observe(list);
        outline.appendChild(list);
        const above = new Set((data.chain || []).map(node => node.id));
        for (const entry of data.tree) {
            const button = document.createElement('button');
            button.type = 'button';
            button.style.setProperty('--depth', entry.depth);
            button.textContent = entry.name || strings.unnamed;
            if (entry.id === data.current) {
                button.className = 'current';
                button.setAttribute('aria-current', 'true');
            } else if (above.has(entry.id)) {
                button.className = 'above';
            }
            button.addEventListener('click', () => refreshDirectory(entry.id));
            list.appendChild(button);
        }
        panel.appendChild(outline);
    }

    const intro = document.createElement('p');
    intro.className = 'intro';
    intro.textContent = strings.inheritance;
    panel.appendChild(intro);

    const chain = data.chain || [];
    if (chain.length > 1) {
        const above = document.createElement('details');
        above.open = state.directoryAboveOpen || false;
        above.addEventListener('toggle', () => { state.directoryAboveOpen = above.open; });
        const summary = document.createElement('summary');
        for (const [className, text] of [['when-closed', strings.ancestorsShow],
                                          ['when-open', strings.ancestorsHide]]) {
            const label = document.createElement('span');
            label.className = className;
            label.textContent = text.replace('%1', chain.length - 1);
            summary.appendChild(label);
        }
        above.appendChild(summary);
        summary.addEventListener('click', e => {
            e.preventDefault();
            toggleAnimated(above, summary);
        });
        chain.slice(0, -1).forEach((node, depth) => {
            above.appendChild(directoryCard(node, depth, false));
        });
        panel.appendChild(above);
    }
    if (chain.length) {
        const current = directoryCard(chain[chain.length - 1], chain.length - 1, true);
        current.classList.add('current');
        const heading = document.createElement('h2');
        heading.className = 'current-label';
        heading.textContent = strings.currentDirectory;
        current.prepend(heading);
        panel.appendChild(current);
    }

    el.main.appendChild(section);
    return 1;
}

function refreshApplicability() {
    for (const row of el.main.querySelectorAll('.row')) {
        const item = state.items.find(i => i.key === row.dataset.key);
        if (!item || !item.appliesWhen) continue;

        const clauses = item.appliesWhen.map(clause =>
            Object.assign({other: state.items.find(i => i.key === clause.key)}, clause));
        const applies = clauses.some(c => !c.other || c.other.value === c.value);

        row.classList.toggle('inapplicable', !applies);
        for (const node of row.querySelectorAll('input, select, textarea, button'))
            node.disabled = !applies || node.dataset.busy === 'true';

        const note = row.querySelector('.note');
        note.hidden = applies;
        if (!applies) note.textContent = notUsedSentence(clauses, state.strings);
    }
}

function notUsedSentence(clauses, strings) {
    return strings.notUsedWhile.replace('%1', clauses.map(c =>
        typeof c.value === 'boolean'
            ? (c.value ? strings.clauseOff : strings.clauseOn).replace('%1', c.other.label)
            : strings.clauseNot.replace('%1', c.other.label).replace('%2', c.label)
    ).join(strings.clauseJoin));
}

function matches(item, query, categoryLabel) {
    if (!query) return true;
    const haystack = (item.label + ' ' + (item.hint || '') + ' ' +
                      (item.choiceLabels || []).join(' ') + ' ' +
                      (item.group || '') + ' ' +
                      categoryLabel + ' ' + item.key).toLowerCase();
    return query.split(/\s+/).every(word => haystack.includes(word));
}

function markFound(root, query) {
    const words = query.split(/\s+/).filter(Boolean)
        .map(w => new RegExp(w.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'), 'giu'));
    if (!words.length) return;
    const walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, {
        acceptNode: node => node.parentElement.closest('option, textarea, script, style, mark')
            ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT,
    });
    const nodes = [];
    while (walker.nextNode()) nodes.push(walker.currentNode);
    for (const node of nodes) {
        const text = node.nodeValue;
        const covered = [];
        for (const re of words) {
            re.lastIndex = 0;
            for (let m; (m = re.exec(text));)
                for (let i = m.index; i < re.lastIndex; i++) covered[i] = true;
        }
        if (!covered.length) continue;
        const parts = document.createDocumentFragment();
        for (let at = 0; at < text.length;) {
            let end = at;
            while (end < text.length && !!covered[end] === !!covered[at]) end++;
            const part = text.slice(at, end);
            if (covered[at]) {
                const hit = document.createElement('mark');
                hit.textContent = part;
                parts.appendChild(hit);
            } else {
                parts.appendChild(document.createTextNode(part));
            }
            at = end;
        }
        node.replaceWith(parts);
    }
}

function renderRows(category, query, searching) {
    const items = state.items.filter(
        i => i.category === category.name && matches(i, query, category.label));
    if (!items.length) return 0;

    const section = document.createElement('section');
    section.className = 'rows';
    if (searching) {
        const heading = document.createElement('h2');
        heading.textContent = category.label;
        section.appendChild(heading);
    }
    let group = '';
    let card = null;
    for (const item of items) {
        if (!card || (item.group && item.group !== group)) {
            const title = item.group || (searching ? '' : category.label);
            if (title) {
                const heading = document.createElement('h3');
                heading.className = 'group';
                heading.textContent = title;
                section.appendChild(heading);
            }
            card = document.createElement('div');
            card.className = 'card';
            section.appendChild(card);
        }
        group = item.group || '';
        card.appendChild(buildRow(item));
    }
    el.main.appendChild(section);
    return items.length;
}

function render() {
    if (stopRecording) stopRecording();
    if (stopDrag) stopDrag();
    if (closeActionPicker) closeActionPicker();
    hideFloatingToggle();
    pinned.disconnect();
    document.documentElement.style.removeProperty('--pin-top');
    const query = state.query.trim().toLowerCase();
    const searching = query !== '';

    const oldDirectoryList = el.main.querySelector('.dir-tree-list');
    const directoryScroll = oldDirectoryList
        ? { top: oldDirectoryList.scrollTop, left: oldDirectoryList.scrollLeft } : null;
    el.main.querySelectorAll('section').forEach(s => s.remove());

    document.body.classList.toggle('wide',
        !searching && !!state.inputs && state.current === state.inputs.category);

    let shown = 0;
    for (const category of shownCategories()) {
        if (!searching && category.name !== state.current) continue;

        if (state.inputs && category.name === state.inputs.category) {
            const rows = renderRows(category, query, searching);
            shown += rows + renderInputs(query, searching, category.label, rows > 0);
            continue;
        }
        if (state.menus && category.name === state.menus.category) {
            shown += renderMenus(query, searching, category.label);
            continue;
        }
        if (category.name === 'searchengines') {
            shown += renderEngines(query, searching, category.label);
            continue;
        }
        if (category.name === 'passwords') {
            shown += renderPasswords(query, searching, category.label);
            continue;
        }
        if (category.name === 'permissions') {
            shown += renderPermissions(query, searching, category.label);
            continue;
        }
        if (category.name === 'profiles') {
            shown += renderProfiles(query, searching, category.label);
            continue;
        }
        if (category.name === 'downloads') {
            const rows = renderRows(category, query, searching);
            shown += rows + renderDownloads(query, searching, category.label, rows > 0);
            continue;
        }
        if (category.name === 'directory') {
            if (!searching) shown += renderDirectory();
            continue;
        }

        shown += renderRows(category, query, searching);
    }

    refreshApplicability();
    for (const section of el.main.querySelectorAll('section')) markFound(section, query);

    el.empty.hidden = shown !== 0;
    el.empty.textContent = state.strings.noMatch;

    for (const button of el.nav.querySelectorAll('button'))
        button.setAttribute('aria-current', String(!searching && button.dataset.name === state.current));

    const directoryList = el.main.querySelector('.dir-tree-list');
    if (directoryList && directoryScroll) {
        directoryList.scrollTop = directoryScroll.top;
        directoryList.scrollLeft = directoryScroll.left;
    }
}

function jumpToSetting(key) {
    const item = state.items.find(i => i.key === key);
    if (!item) return;
    state.jumpTo = key;
    if (window.location.hash.slice(1) === item.category) showCategory(item.category);
    else window.location.hash = item.category;
}

function showCategory(name) {
    state.current = name;
    state.query = '';
    el.search.value = '';
    window.scrollTo(0, 0);
    render();
    if (state.jumpTo) {
        const row = el.main.querySelector('.row[data-key="' + CSS.escape(state.jumpTo) + '"]');
        state.jumpTo = null;
        if (row) {
            row.scrollIntoView({block: 'center'});
            row.classList.add('spot');
            setTimeout(() => row.classList.remove('spot'), 1800);
        }
    }
    if (state.inputs && name === state.inputs.category) refreshInputs();
    if (state.menus && name === state.menus.category) refreshMenus();
    if (name === 'searchengines') refreshEngines();
    if (name === 'passwords') refreshPasswords();
    if (name === 'permissions') refreshPermissions();
    if (name === 'profiles') refreshProfiles();
    if (name === 'downloads') refreshDownloads();
    if (name === 'directory') refreshDirectory(state.directoryId);
}

function shownCategories() {
    return state.categories.filter(category => !category.hidden || state.revealed);
}

function buildNav() {
    el.nav.replaceChildren();
    for (const category of shownCategories()) {
        if (category.divider && el.nav.children.length) {
            const line = document.createElement('hr');
            line.className = 'nav-divider';
            el.nav.appendChild(line);
        }
        const button = document.createElement('button');
        button.type = 'button';
        button.dataset.name = category.name;
        button.textContent = category.label;
        button.addEventListener('click', () => {
            if (window.location.hash.slice(1) === category.name) showCategory(category.name);
            else window.location.hash = category.name;
        });
        el.nav.appendChild(button);
    }
    const note = document.createElement('p');
    note.className = 'nav-note';
    note.textContent = state.strings.autosave;
    el.nav.appendChild(note);
}

function categoryOfFragment() {
    const name = window.location.hash.slice(1).split('?')[0];
    const categories = state.categories.filter(category => !category.hidden || state.revealed);
    if (categories.some(category => category.name === name)) return name;
    return categories.length ? categories[0].name : null;
}

function findOfFragment() {
    const found = window.location.hash.split('?find=')[1];
    if (!found) return '';
    try { return decodeURIComponent(found); } catch (e) { return ''; }
}
function showFindOfFragment() {
    const find = findOfFragment();
    if (!find) return;
    if (categoryOfFragment() === 'input') state.inputEditing = true;
    state.query = find;
    el.search.value = find;
    render();
}

async function refreshValues() {
    let changed = false;
    try {
        const schema = await api('schema');
        for (const fresh of schema.items) {
            const item = state.items.find(i => i.key === fresh.key);
            if (item && !sameValue(item.value, fresh.value)) {
                item.value = fresh.value;
                changed = true;
            }
        }
    } catch (e) {
    }
    if (state.current === 'directory' && !state.query.trim())
        refreshDirectory(state.directoryId);
    else if (changed)
        render();
    if (!state.inputBusy && state.inputs && state.current === state.inputs.category) refreshInputs();
    if (!state.inputBusy && state.menus && state.current === state.menus.category) refreshMenus();
    if (state.current === 'searchengines') refreshEngines();
}

async function main() {
    const embedded = document.getElementById('schema');
    const schema = embedded ? JSON.parse(embedded.textContent) : await api('schema');
    if (embedded) embedded.remove();
    if (schema.translucent) document.documentElement.classList.add('translucent');
    state.strings = schema.strings;
    state.categories = schema.categories;
    state.items = schema.items;
    state.inputs = schema.inputs || null;
    state.menus = schema.menus || null;
    state.engines = schema.engines || null;
    state.current = categoryOfFragment();

    document.title = state.strings.title;
    const title = document.getElementById('title');
    title.textContent = state.strings.title;
    title.addEventListener('click', event => {
        if (event.detail !== 3 || state.revealed) return;
        if (!state.categories.some(category => category.hidden)) return;
        state.revealed = true;
        window.getSelection().removeAllRanges();
        buildNav();
        const name = state.categories.find(category => category.hidden).name;
        if (window.location.hash.slice(1).split('?')[0] === name) showCategory(name);
        else window.location.hash = name;
    });
    el.search.placeholder = state.strings.search;

    buildNav();
    render();
    showFindOfFragment();
    document.documentElement.classList.remove('loading');
    if (state.categories.some(category => category.name === 'passwords')) refreshPasswords();
    if (state.categories.some(category => category.name === 'permissions')) refreshPermissions();
    if (state.categories.some(category => category.name === 'profiles')) refreshProfiles();
    if (state.categories.some(category => category.name === 'downloads')) refreshDownloads();
    if (state.current === 'directory') refreshDirectory(null);

    document.addEventListener('visibilitychange', () => {
        if (document.visibilityState === 'visible') refreshValues();
    });

    window.addEventListener('hashchange', () => {
        const name = categoryOfFragment();
        if (name !== null) showCategory(name);
        showFindOfFragment();
    });

    let searchTimer = 0;
    el.search.addEventListener('input', () => {
        clearTimeout(searchTimer);
        searchTimer = setTimeout(() => {
            state.query = el.search.value;
            render();
        }, 90);
    });
}

main().catch(e => {
    const prefix = (state.strings && state.strings.loadFailed)
        || 'Could not load the settings: ';
    document.body.textContent = prefix + e.message;
    document.documentElement.classList.remove('loading');
});
