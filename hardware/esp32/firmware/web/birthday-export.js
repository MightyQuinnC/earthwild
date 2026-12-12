/* Earthwild birthday card exporter. The C++ UI renders every owned pet; this
 * adapter only stitches complete 368x400 tiles into a local PNG. No network. */
(function () {
  'use strict';
  var busy = false;
  var previewUrl = null;
  var preview = null;
  var BASE_WIDTH = 368;
  var TILE_HEIGHT = 400;
  var MAX_DIMENSION = 32760;
  var MAX_PIXELS = 16 * 1024 * 1024;

  function status(text, error) {
    var note = document.getElementById('notice');
    if (note) { note.textContent = text; note.classList.toggle('error', !!error); }
  }
  function captureControls(active) {
    if (typeof window.earthwildBirthdayCapture === 'function') window.earthwildBirthdayCapture(active);
  }
  function frame() { return new Promise(function (resolve) { requestAnimationFrame(resolve); }); }
  function encode(canvas) {
    return new Promise(function (resolve, reject) {
      try {
        canvas.toBlob(function (blob) {
          if (blob && blob.size) resolve(blob);
          else reject(new Error('The browser could not create this PNG. Your monsters are safe.'));
        }, 'image/png');
      } catch (e) { reject(new Error('This browser could not save the card as a PNG.')); }
    });
  }
  function disposePreview() {
    if (previewUrl) { URL.revokeObjectURL(previewUrl); previewUrl = null; }
    if (preview) { preview.remove(); preview = null; }
  }
  function showPreview(blob) {
    disposePreview();
    previewUrl = URL.createObjectURL(blob);
    var sheet = document.createElement('dialog');
    sheet.setAttribute('aria-labelledby', 'birthday-png-title');
    sheet.setAttribute('data-earthwild-birthday', '');
    sheet.style.cssText = 'box-sizing:border-box;width:min(calc(100% - 24px),440px);max-height:calc(100dvh - 24px);overflow:auto;background:#1b3531;color:#edf1d5;border:1px solid #819b7c;border-radius:7px;padding:14px;';
    var title = document.createElement('h2');
    title.id = 'birthday-png-title';title.textContent = 'Your birthday card';
    title.style.cssText = 'font:600 16px ui-monospace,monospace;margin:0 0 12px;';
    var image = document.createElement('img');
    image.src = previewUrl;image.alt = 'Happy Birthday — your player and every owned monster at the party';
    image.style.cssText = 'display:block;width:100%;height:auto;image-rendering:pixelated;border-radius:4px;';
    var actions = document.createElement('div');
    actions.style.cssText = 'display:flex;gap:8px;margin-top:12px;';
    var save = document.createElement('a');
    save.href = previewUrl;save.download = 'Earthwild-Birthday.png';save.textContent = 'Save PNG';
    save.style.cssText = 'display:flex;align-items:center;justify-content:center;min-height:44px;flex:1;border:1px solid #819b7c;border-radius:5px;background:#2b4941;color:#f0efcf;text-decoration:none;font:14px ui-monospace,monospace;';
    var close = document.createElement('button');
    close.type = 'button';close.textContent = 'Close';
    close.style.cssText = 'min-height:44px;border:1px solid #819b7c;border-radius:5px;background:#2b4941;color:#f0efcf;padding:8px 16px;font:14px ui-monospace,monospace;';
    close.onclick = function () { sheet.close(); };
    var hint = document.createElement('p');
    hint.textContent = 'You can also touch and hold the card to save it.';
    hint.style.cssText = 'font:11px/1.5 ui-monospace,monospace;margin:10px 0 0;color:#b7ccb5;';
    actions.append(save, close);sheet.append(title, image, actions, hint);
    sheet.addEventListener('close', function () { disposePreview(); });
    document.body.appendChild(sheet);preview = sheet;sheet.showModal();
  }
  window.earthwildExportBirthday = async function () {
    if (busy) return false;
    busy = true;
    var locked = false;
    var surface = null;
    try {
      // Leave the LVGL button event before asking the same UI to render tiles.
      await frame();
      var module = window.Module;
      if (!module || typeof module._earthwild_birthday_export_begin !== 'function' ||
          typeof module._earthwild_birthday_export_tile !== 'function' ||
          typeof module._earthwild_birthday_export_end !== 'function')
        throw new Error('Refresh the game to load birthday card sharing.');
      var height = module._earthwild_birthday_export_begin();
      if (!Number.isSafeInteger(height) || height < 1)
        throw new Error('Open your birthday card before saving it.');
      locked = true;captureControls(true);
      if (height > MAX_DIMENSION || BASE_WIDTH * height > MAX_PIXELS)
        throw new Error('The whole party is too large for one PNG in this browser. No monsters were left out.');
      var source = document.getElementById('game');
      if (!source || source.width !== BASE_WIDTH || source.height < TILE_HEIGHT)
        throw new Error('The game screen is not ready to render your whole party.');
      var scale = height * 2 <= MAX_DIMENSION && BASE_WIDTH * height * 4 <= MAX_PIXELS ? 2 : 1;
      surface = document.createElement('canvas');
      surface.width = BASE_WIDTH * scale;surface.height = height * scale;
      var context = surface.getContext('2d');
      if (!context || surface.width !== BASE_WIDTH * scale || surface.height !== height * scale)
        throw new Error('This browser does not have enough room for the complete card.');
      context.imageSmoothingEnabled = false;
      status('Making a PNG of the whole party…');
      for (var offset = 0; offset < height; offset += TILE_HEIGHT) {
        if (!module._earthwild_birthday_export_tile(offset))
          throw new Error('A monster could not be read. The complete card was not saved.');
        var rows = Math.min(TILE_HEIGHT, height - offset);
        context.drawImage(source, 0, 0, BASE_WIDTH, rows,
                          0, offset * scale, BASE_WIDTH * scale, rows * scale);
        await frame();
      }
      // Restoring the game never marks a birthday notice read or changes pets.
      module._earthwild_birthday_export_end();locked = false;
      var blob = await encode(surface);
      showPreview(blob);status('Your complete birthday card is ready.');
      return true;
    } catch (error) {
      if (preview && !preview.open) disposePreview();
      status(error && error.message ? error.message : 'The card could not be saved. Try again.', true);
      return false;
    } finally {
      if (locked) {
        try { window.Module._earthwild_birthday_export_end(); } catch (_) {}
      }
      captureControls(false);
      if (surface) { surface.width = 0;surface.height = 0; }
      busy = false;
    }
  };
  window.addEventListener('pagehide', disposePreview);
})();
