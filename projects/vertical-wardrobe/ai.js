(() => {
  'use strict';

  const $ = (selector) => document.querySelector(selector);
  const MAX_PERSON_BYTES = 20 * 1024 * 1024;
  const MAX_GARMENT_BYTES = 12 * 1024 * 1024;
  const IMAGE_TYPES = new Set(['image/jpeg', 'image/png', 'image/webp']);
  const DEFAULT_API = 'http://127.0.0.1:8765';

  let personFile = null;
  let garmentFile = null;
  let garmentSource = 'photograph';
  let generatedBlob = null;
  let personPreviewUrl = null;
  let garmentPreviewUrl = null;
  let resultPreviewUrl = null;

  const elements = {
    api: $('#aiApiBase'),
    health: $('#aiCheck'),
    healthState: $('#aiModelStatus'),
    person: $('#aiPersonPhoto'),
    garment: $('#aiGarmentPhoto'),
    personPreview: $('#aiPersonPreview'),
    garmentPreview: $('#aiGarmentPreview'),
    category: $('#aiCategory'),
    garmentType: $('#aiGarmentType'),
    steps: $('#aiSteps'),
    consent: $('#aiConsent'),
    adult: $('#aiAdultConfirm'),
    rights: $('#aiRightsConfirmed'),
    analyze: $('#aiAnalyze'),
    tryOn: $('#aiTryOn'),
    status: $('#aiStatus'),
    segmentation: $('#aiSegmentation'),
    pose: $('#aiPose'),
    analysisPanel: $('#aiAnalysisResults'),
    resultPanel: $('#aiTryOnResult'),
    result: $('#aiResultImage'),
    download: $('#aiDownload'),
    useResult: $('#aiUseResult'),
    useSelectedGarment: $('#aiUseSelectedGarment'),
    busy: $('#aiBusy')
  };

  function setStatus(message, kind = 'neutral') {
    elements.status.textContent = message;
    elements.status.dataset.state = kind;
  }

  function setHealth(message, kind = 'neutral') {
    elements.healthState.textContent = message;
    elements.healthState.dataset.state = kind;
  }

  function apiBase() {
    const raw = (elements.api.value || DEFAULT_API).trim();
    let url;
    try {
      url = new URL(raw);
    } catch {
      throw new Error('Некорректный адрес локального Moi AI сервиса.');
    }
    if (url.protocol !== 'http:' || !['127.0.0.1', 'localhost'].includes(url.hostname) ||
        url.username || url.password || url.pathname !== '/' || url.search || url.hash) {
      throw new Error('Разрешён только HTTP loopback адрес 127.0.0.1 или localhost.');
    }
    return url.origin;
  }

  function revoke(url) {
    if (url) URL.revokeObjectURL(url);
  }

  function bindImage(input, isPerson) {
    input.addEventListener('change', () => {
      const file = input.files && input.files[0];
      if (!file) return;
      const maxBytes = isPerson ? MAX_PERSON_BYTES : MAX_GARMENT_BYTES;
      if (!IMAGE_TYPES.has(file.type)) {
        setStatus('Поддерживаются только JPEG, PNG и WebP.', 'error');
        input.value = '';
        return;
      }
      if (file.size === 0 || file.size > maxBytes) {
        setStatus(isPerson ? 'Фото должно быть не больше 20 МБ.' : 'Фото одежды должно быть не больше 12 МБ.', 'error');
        input.value = '';
        return;
      }

      const nextUrl = URL.createObjectURL(file);
      const preview = isPerson ? elements.personPreview : elements.garmentPreview;
      const previousUrl = isPerson ? personPreviewUrl : garmentPreviewUrl;
      revoke(previousUrl);
      preview.src = nextUrl;
      preview.hidden = false;
      if (isPerson) {
        personFile = file;
        personPreviewUrl = nextUrl;
      } else {
        garmentFile = file;
        garmentSource = 'photograph';
        garmentPreviewUrl = nextUrl;
      }
      setStatus(isPerson ? 'Фото человека подготовлено локально.' : 'Фото одежды подготовлено локально.');
    });
  }

  async function fileToBase64(file) {
    const bytes = new Uint8Array(await file.arrayBuffer());
    let binary = '';
    const chunkSize = 0x8000;
    for (let offset = 0; offset < bytes.length; offset += chunkSize) {
      binary += String.fromCharCode(...bytes.subarray(offset, offset + chunkSize));
    }
    return btoa(binary);
  }

  function consentPayload() {
    return {
      local_consent: elements.consent.checked,
      adult_subject: elements.adult.checked,
      photo_rights_confirmed: elements.rights.checked
    };
  }

  function validateUserInput(requireGarment) {
    if (!personFile) throw new Error('Сначала загрузи фото человека.');
    if (requireGarment && !garmentFile) throw new Error('Сначала загрузи фото одежды.');
    if (!elements.consent.checked || !elements.adult.checked || !elements.rights.checked) {
      throw new Error('Подтверди локальную обработку, совершеннолетие человека и право использовать фото.');
    }
  }

  async function postLocal(path, payload) {
    const response = await fetch(apiBase() + path, {
      method: 'POST',
      mode: 'cors',
      credentials: 'omit',
      cache: 'no-store',
      headers: {
        'Content-Type': 'application/json',
        'X-Moi-Consent': 'true'
      },
      body: JSON.stringify(payload)
    });
    let data;
    try {
      data = await response.json();
    } catch {
      throw new Error('Локальный AI-сервис вернул некорректный ответ.');
    }
    if (!response.ok) throw new Error(data.message || 'Ошибка локального AI: HTTP ' + response.status);
    return data;
  }

  async function checkHealth() {
    elements.health.disabled = true;
    setHealth('Проверяем локальный runtime…', 'pending');
    try {
      const response = await fetch(apiBase() + '/v1/health', {
        method: 'GET', mode: 'cors', credentials: 'omit', cache: 'no-store'
      });
      const data = await response.json();
      if (!response.ok) throw new Error(data.message || 'HTTP ' + response.status);
      if (!data.research_evaluation_allowed) {
        setHealth('AI заблокирован: текущий parser разрешён только для non-commercial research/evaluation', 'warning');
      } else if (!data.package_available) {
        setHealth('Локальный runtime не установлен', 'warning');
      } else if (!data.weights_available || !data.parser_cache_available) {
        setHealth('Не все веса модели загружены в локальный cache', 'warning');
      } else if (data.ready) {
        setHealth('Модель загружена · ' + (data.device || 'локальное устройство'), 'success');
      } else if (data.can_infer && data.runtime_state === 'ready_to_load') {
        setHealth('Модель и веса найдены; загрузка начнётся при первом запросе', 'warning');
      } else {
        setHealth('Локальный AI runtime пока не готов', 'warning');
      }
      setStatus('Фото обрабатываются только локальным сервисом 127.0.0.1.');
    } catch (error) {
      setHealth('Локальный AI-сервис недоступен', 'error');
      setStatus(error.message + ' Запусти локальный runtime по инструкции ниже.', 'error');
    } finally {
      elements.health.disabled = false;
    }
  }

  async function runAnalysis() {
    try {
      validateUserInput(false);
      elements.analyze.disabled = true;
      elements.tryOn.disabled = true;
      elements.busy.hidden = false;
      setStatus('Распознаём силуэт, области тела и опорные точки позы…', 'pending');
      const payload = {
        ...consentPayload(),
        person_image: await fileToBase64(personFile),
        person_mime: personFile.type
      };
      const data = await postLocal('/v1/analyze', payload);
      elements.segmentation.src = 'data:image/png;base64,' + data.segmentation_preview;
      elements.pose.src = 'data:image/png;base64,' + data.pose_preview;
      elements.analysisPanel.hidden = false;
      setStatus('Сегментация тела и оценка позы выполнены локально.', 'success');
    } catch (error) {
      setStatus(error.message, 'error');
    } finally {
      elements.analyze.disabled = false;
      elements.tryOn.disabled = false;
      elements.busy.hidden = true;
    }
  }

  async function runTryOn() {
    try {
      validateUserInput(true);
      elements.analyze.disabled = true;
      elements.tryOn.disabled = true;
      elements.busy.hidden = false;
      setStatus('AI подгоняет выбранную вещь по позе и контуру фигуры…', 'pending');
      const payload = {
        ...consentPayload(),
        person_image: await fileToBase64(personFile),
        person_mime: personFile.type,
        garment_image: await fileToBase64(garmentFile),
        garment_mime: garmentFile.type,
        category: elements.category.value,
        garment_photo_type: elements.garmentType.value,
        num_timesteps: Number(elements.steps.value),
        seed: 42,
        garment_source: garmentSource
      };
      const data = await postLocal('/v1/try-on', payload);
      const binary = atob(data.image);
      const bytes = new Uint8Array(binary.length);
      for (let i = 0; i < binary.length; i += 1) bytes[i] = binary.charCodeAt(i);
      generatedBlob = new Blob([bytes], { type: data.mime_type || 'image/png' });
      revoke(resultPreviewUrl);
      resultPreviewUrl = URL.createObjectURL(generatedBlob);
      elements.result.src = resultPreviewUrl;
      elements.resultPanel.hidden = false;
      setStatus('AI-примерка готова. Результат создан локально и пока существует только в этой вкладке.', 'success');
    } catch (error) {
      setStatus(error.message, 'error');
    } finally {
      elements.analyze.disabled = false;
      elements.tryOn.disabled = false;
      elements.busy.hidden = true;
    }
  }

  async function useSelectedGarment() {
    const studio = window.VerticalWardrobeStudio;
    const selected = studio && typeof studio.getSelectedGarmentReference === 'function'
      ? studio.getSelectedGarmentReference()
      : null;
    if (!selected) {
      setStatus('Сначала выбери в ручной примерочной одну из десяти встроенных моделей одежды. Пользовательские слои пока нужно передавать отдельным фото.', 'error');
      return;
    }

    elements.useSelectedGarment.disabled = true;
    try {
      const blob = await studio.renderGarmentReference(selected.id);
      const file = new File([blob], 'moi-' + selected.id + '-catalog-reference.png', { type: 'image/png' });
      const nextUrl = URL.createObjectURL(file);
      revoke(garmentPreviewUrl);
      garmentPreviewUrl = nextUrl;
      garmentFile = file;
      garmentSource = 'catalog_svg_reference';
      elements.garment.value = '';
      elements.garmentPreview.src = nextUrl;
      elements.garmentPreview.hidden = false;
      elements.category.value = selected.category;
      elements.garmentType.value = 'flat-lay';
      setStatus('Эскиз «' + selected.name + '» подключён как визуальный референс. Это SVG-модель каталога, не фото ткани или изделия; AI-результат остаётся иллюстративным.', 'warning');
    } catch (error) {
      setStatus(error.message || 'Не удалось подготовить эскиз каталога.', 'error');
    } finally {
      elements.useSelectedGarment.disabled = false;
    }
  }

  function downloadResult() {
    if (!generatedBlob) return;
    const url = URL.createObjectURL(generatedBlob);
    const anchor = document.createElement('a');
    anchor.href = url;
    anchor.download = 'moi-ai-try-on-' + new Date().toISOString().replace(/[:.]/gu, '-') + '.png';
    document.body.appendChild(anchor);
    anchor.click();
    anchor.remove();
    window.setTimeout(() => URL.revokeObjectURL(url), 1000);
  }

  function useResultAsBase() {
    if (!generatedBlob) return;
    personFile = new File([generatedBlob], 'moi-generated-base.png', { type: 'image/png' });
    revoke(personPreviewUrl);
    personPreviewUrl = URL.createObjectURL(personFile);
    elements.personPreview.src = personPreviewUrl;
    elements.personPreview.hidden = false;
    setStatus('Результат выбран как новая основа. Следующая AI-примерка может накапливать генеративные артефакты.', 'warning');
  }

  if (!elements.api) return;
  elements.api.value = DEFAULT_API;
  bindImage(elements.person, true);
  bindImage(elements.garment, false);
  elements.health.addEventListener('click', checkHealth);
  elements.analyze.addEventListener('click', runAnalysis);
  elements.tryOn.addEventListener('click', runTryOn);
  elements.download.addEventListener('click', downloadResult);
  elements.useResult.addEventListener('click', useResultAsBase);
  elements.useSelectedGarment.addEventListener('click', useSelectedGarment);
  window.addEventListener('pagehide', () => {
    revoke(personPreviewUrl);
    revoke(garmentPreviewUrl);
    revoke(resultPreviewUrl);
  }, { once: true });
  setHealth('AI runtime не проверен', 'neutral');
})();
