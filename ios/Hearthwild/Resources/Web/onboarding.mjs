import {pixelSpriteMarkup} from './pixel-art.mjs?v=8.2';
const STARTER_COPY = {
  GR05: {
    name: 'Dewdrop',
    temperament: 'A tiny slime. A very big personality.',
    tagline: 'Small blob. Huge feelings.',
    description: 'A soft mint jelly with a warm little glow, a wobbly smile, and plenty of opinions.'
  }
};

const escape = value => String(value ?? '').replace(/[&<>"']/g, character => ({
  '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
}[character]));

function availableStarters(starters) {
  if (!Array.isArray(starters) || starters.length === 0) return ['GR05'];
  return [...new Set(starters.map(starter => typeof starter === 'string' ? starter : starter?.speciesId || starter?.id))]
    .filter(id => id === 'GR05');
}

function progress(step) {
  return '<ol class="onboarding-progress" aria-label="Your first chapter">' +
    ['The arrival', 'A little promise', 'Your companion'].map((label, index) =>
      '<li class="' + (index === step ? 'current' : index < step ? 'complete' : '') + '"' +
      (index === step ? ' aria-current="step"' : '') + '><span></span><span class="onboarding-step-label">' +
      label + '</span></li>').join('') + '</ol>';
}

function chapterArtwork(step) {
  return '<div class="onboarding-art' + (step === 1 ? ' second-chapter' : '') + '">' +
    '<img src="./assets/intro-hearth.svg" alt="A fading lantern beside a woodland gate, an old letter, and a quiet home waiting beyond the trees" draggable="false">' +
    '<div class="onboarding-art-note">' + (step === 0 ? 'A light worth coming home to.' : 'Every great journey begins with one little heartbeat.') + '</div></div>';
}

function renderStory(step) {
  if (step === 0) {
    return '<div class="onboarding-story-layout">' + chapterArtwork(step) +
      '<div class="onboarding-story-copy"><p class="onboarding-kicker">CHAPTER ONE · THE QUIET HEARTH</p>' +
      '<h1 id="onboarding-title">A little light<br>is waiting for you.</h1>' +
      '<p>You arrive at the old waystation at dusk, carrying a letter and a key. The Hearth lantern is barely glowing. Once, humans and monsters lived here as partners.</p>' +
      '<p>“Monster Masters kept that promise,” says Mira, its wandering caretaker. “Together they lit towns and built wonderful things. The lights have faded. Perhaps you and one little friend can bring them back.”</p>' +
      '<button type="button" class="button primary onboarding-next" data-action="story-next">Step through the gate</button></div></div>';
  }
  return '<div class="onboarding-story-layout">' + chapterArtwork(step) +
    '<div class="onboarding-story-copy"><p class="onboarding-kicker">MIRA’S FIRST LESSON</p>' +
    '<h1 id="onboarding-title">Start with<br>someone small.</h1>' +
    '<p>“A Monster Master begins by listening,” Mira says. A baby slime peeks out from behind her lantern. “Care for this little heart. Trust grows from small, everyday kindness.”</p>' +
    '<p>Beyond home, unruly guardians keep the town lights dark. Help them trust people again, then rebuild with your companions. Old tools, workshops, and even skyship plans are waiting to be rediscovered.</p>' +
    '<div class="onboarding-promise"><strong>Earn your second companion</strong><ul><li>Raise your starter from Baby to Young.</li>' +
    '<li>Build your bond to 65.</li><li>Complete three Trail encounters together.</li></ul>' +
    '<p>Later, two Adults can begin a new bloodline.</p></div>' +
    '<button type="button" class="button primary onboarding-next" data-action="story-next">Meet my first companion</button></div></div>';
}

function renderChoice(ids, selectedSpeciesId, nickname) {
  if(ids.length===1)selectedSpeciesId=ids[0];
  const selected = ids.includes(selectedSpeciesId) ? STARTER_COPY[selectedSpeciesId] : null;
  return '<div class="onboarding-choice-header"><p class="onboarding-kicker">ONE COMPANION. YOUR FIRST STORY.</p>' +
    '<h1 id="onboarding-title">A little slime.<br>Your first friend.</h1>' +
    '<p>Dewdrop has already decided you belong together. One tiny slime is the beginning of a new promise between people and monsters.</p></div>' +
    '<div class="onboarding-starters slime-starter" aria-label="Your baby slime starter">' + ids.map(id => {
      const starter = STARTER_COPY[id], active = id === selectedSpeciesId;
      return '<button type="button" class="onboarding-starter' + (active ? ' selected' : '') +
        '" data-action="starter-choice" data-species="' + id + '" aria-pressed="' + active + '">' +
        '<span class="onboarding-starter-check" aria-hidden="true">' + (active ? '✓' : '') + '</span>' +
        pixelSpriteMarkup({speciesId:id,stage:1,name:'Baby '+starter.name,className:'starter-pixel'}) +
        '<span class="onboarding-starter-type">' + starter.temperament + '</span>' +
        '<strong>' + starter.name + '</strong><span class="onboarding-starter-tagline">' + starter.tagline + '</span>' +
        '<span class="onboarding-starter-description">' + starter.description + '</span></button>';
    }).join('') + '</div>' +
    '<div class="onboarding-choice-footer"><div class="onboarding-name-field"><label for="starter-name">A nickname, if you like</label>' +
    '<input id="starter-name" type="text" maxlength="24" autocomplete="off" enterkeyhint="done" value="' + escape(nickname) +
    '" placeholder="' + (selected ? selected.name : 'Choose your companion first') + '"' + (selected ? '' : ' disabled') + '></div>' +
    '<div class="onboarding-choice-action"><button type="button" class="button primary" data-action="begin-journey"' +
    (selected ? '' : ' disabled') + '>' + (selected ? 'Bring ' + selected.name + ' home' : 'Choose one little friend') +
    '</button><p>Your starter begins as a Baby. Young comes next; only Adults can breed.</p></div></div>';
}

export function renderOnboarding({ step = 0, starters, selectedSpeciesId = '', nickname = '' } = {}) {
  const safeStep = Number.isFinite(step) ? Math.max(0, Math.min(2, Math.floor(step))) : 0;
  const ids = availableStarters(starters);
  return '<section class="onboarding" aria-labelledby="onboarding-title"><header class="onboarding-brand">' +
    '<img src="./assets/icon.svg" alt="" draggable="false"><div><strong>Hearthwild</strong><span>Take the little road home</span></div></header>' +
    progress(safeStep) + (safeStep === 2 ? renderChoice(ids, selectedSpeciesId, nickname) : renderStory(safeStep)) +
    '<footer class="onboarding-footer">A home is built one small friendship at a time.</footer></section>';
}
