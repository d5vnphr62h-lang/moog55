/* M55 Pocket patch bank: 12 immutable factory entries, 4 user slots, separate INIT workbuffer. */
(function (root, factory) {
  const api = factory();
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.M55PATCHBANK = api;
})(typeof globalThis !== 'undefined' ? globalThis : this, function () {
  'use strict';
  const USER_SLOTS = 4;
  const keyFor = (slot) => 'm55.user.slot.' + (slot + 1);
  const clone = (value) => JSON.parse(JSON.stringify(value));

  function create(patches, storage, isValid) {
    if (!Array.isArray(patches) || !storage || typeof storage.getItem !== 'function' || typeof storage.setItem !== 'function') {
      throw new TypeError('patch bank requires patches and storage getItem/setItem');
    }
    const init = patches.find(p => p && p.id === 'init');
    const factory = patches.filter(p => p && p.id !== 'init');
    if (!init || factory.length !== 12) throw new Error('patch bank requires M55 INIT and exactly 12 factory patches');
    const valid = typeof isValid === 'function' ? isValid : () => true;
    const initIndex = factory.length + USER_SLOTS;
    const count = initIndex + 1;

    function readSlot(slot) {
      let raw;
      try { raw = storage.getItem(keyFor(slot)); } catch (_) { return { empty: false, corrupt: true, patch: null }; }
      if (raw == null) return { empty: true, corrupt: false, patch: null };
      try {
        const patch = JSON.parse(raw);
        if (!patch || typeof patch !== 'object' || !valid(patch)) return { empty: false, corrupt: true, patch: null };
        patch.id = 'user-slot-' + (slot + 1);
        return { empty: false, corrupt: false, patch };
      } catch (_) {
        return { empty: false, corrupt: true, patch: null };
      }
    }

    function getEntry(index) {
      const i = ((index % count) + count) % count;
      if (i < factory.length) return { index: i, kind: 'factory', number: i + 1, patch: clone(factory[i]), empty: false, corrupt: false };
      if (i < initIndex) {
        const slot = i - factory.length, saved = readSlot(slot);
        const patch = saved.patch ? clone(saved.patch) : clone(init);
        if (saved.empty) {
          patch.id = 'user-slot-' + (slot + 1);
          patch.name = 'USER ' + (slot + 1) + ' EMPTY';
          if (patch.params) patch.params.name = patch.name;
        }
        return { index: i, kind: 'user', slot: slot + 1, patch, empty: saved.empty, corrupt: saved.corrupt };
      }
      return { index: initIndex, kind: 'init', patch: clone(init), empty: false, corrupt: false };
    }

    function save(index, patch, options) {
      const i = ((index % count) + count) % count;
      if (i < factory.length || i >= initIndex) return { ok: false, reason: 'target' };
      const slot = i - factory.length;
      const current = readSlot(slot);
      if (current.corrupt) return { ok: false, reason: 'corrupt', slot: slot + 1 };
      if (!current.empty && !(options && options.confirmOverwrite === true)) return { ok: false, reason: 'confirm', slot: slot + 1 };
      if (!patch || typeof patch !== 'object' || !valid(patch)) return { ok: false, reason: 'invalid', slot: slot + 1 };
      const saved = clone(patch);
      saved.id = 'user-slot-' + (slot + 1);
      try { storage.setItem(keyFor(slot), JSON.stringify(saved)); } catch (_) { return { ok: false, reason: 'storage', slot: slot + 1 }; }
      return { ok: true, slot: slot + 1, index: factory.length + slot, patch: saved, overwrote: !current.empty };
    }

    function importTemplate(index, template, options) {
      if (!template || template.schema !== 2 || !valid(template)) return { ok: false, reason: 'invalid' };
      return save(index, template, options);
    }

    return Object.freeze({ factoryCount: factory.length, userSlotCount: USER_SLOTS, initIndex, count, getEntry, save, importTemplate });
  }
  return Object.freeze({ create, USER_SLOTS });
});
