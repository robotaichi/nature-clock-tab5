// --- 設定・状態管理 ---
const state = {
    timezone: 'Asia/Tokyo',
    width: 0, height: 0, ctx: null, lastFrameTime: 0,
    entities: [], stars: [], moon: null, aurora: null, house: null, sun: null, constellation: null,
    rainbow: null,
    windOffset: 0, currentWindSpeed: 0.2, targetWindSpeed: 0.2, currentHourFloat: 0,
    weather: 'clear', precipitations: [],
    snowLevel: 0, // 0.0(なし) 〜 1.0(真っ白)
    isDPressed: false
};

// DOM要素
const canvas = document.getElementById('worldCanvas');
const dateTextObj = document.getElementById('date-text');
const timeTextObj = document.getElementById('time-text');
const cityLabel = document.getElementById('city-label');
const body = document.body;

// --- 初期化 ---
function init() {
    state.ctx = canvas.getContext('2d');
    
    chrome.storage.local.get(['timezone'], (result) => { 
        if (result.timezone) state.timezone = result.timezone; 
        updateClock(); 
        
        resize(); 
        window.addEventListener('resize', resize);
    });
    
    window.addEventListener('keydown', (e) => { if(e.key.toLowerCase() === 'd') state.isDPressed = true; });
    window.addEventListener('keyup', (e) => { if(e.key.toLowerCase() === 'd') state.isDPressed = false; });

    setupEventListeners(); setupUIHiding(); 
    setupDebugMenu();
    requestAnimationFrame(loop); setInterval(checkRandomEvents, 5000);
}

function resize() {
    const oldW = state.width;
    const oldH = state.height;

    state.width = window.innerWidth; state.height = window.innerHeight;
    canvas.width = state.width; canvas.height = state.height;
    
    // 初回初期化
    if (oldW === 0 || state.stars.length === 0) {
        initEnvironment();
        if (!state.moon) state.moon = new Moon(state.width, state.height);
    } else {
        // リサイズ時の位置補正 (スケール比率で全エンティティの座標を更新)
        const scaleX = state.width / oldW;
        const scaleY = state.height / oldH;

        // 一般エンティティ(動物、鳥、エフェクト等)の位置調整
        state.entities.forEach(e => {
            e.x *= scaleX;
            e.y *= scaleY;
        });

        // 星の位置調整
        state.stars.forEach(s => {
            s.ix *= scaleX;
            s.iy *= scaleY;
        });

        // 月の位置調整
        if (state.moon) {
            state.moon.pos.x *= scaleX;
            state.moon.pos.y *= scaleY;
        }
        
        if(state.aurora) { state.aurora.w = state.width; state.aurora.h = state.height; }
        if(state.rainbow) { state.rainbow.w = state.width; state.rainbow.h = state.height; state.rainbow.cy *= scaleY; }
    }
    
    // 家の位置更新（住人の状態維持）
    const newHouseX = state.width * 0.72;
    const newHouseY = state.height * 0.62;

    if (!state.house) {
        state.house = new House(newHouseX, newHouseY);
        const isN = state.currentHourFloat < 6 || state.currentHourFloat >= 18;
        state.house.update(0, isN); 
    } else {
        // 家の移動量に合わせて住人をシフト
        const diffX = newHouseX - state.house.x;
        state.house.x = newHouseX;
        state.house.y = newHouseY;

        state.house.residents.forEach(r => {
            r.x += diffX;
            r.baseY = newHouseY;
            r.y = newHouseY; 
            r.doorStepX = state.house.x + 5;
            r.insideX = state.house.x + 10;
            if (r.targetX !== undefined) r.targetX += diffX;
        });
    }
}

function updateClock() {
    const now = new Date(); let tz = state.timezone; try { new Intl.DateTimeFormat('ja-JP', { timeZone: tz }); } catch (e) { tz = 'UTC'; }
    const optionsDate = { timeZone: tz, year: 'numeric', month: '2-digit', day: '2-digit', weekday: 'short' };
    const optionsTime = { timeZone: tz, hour: '2-digit', minute: '2-digit', second: '2-digit', hour12: false };
    dateTextObj.textContent = new Intl.DateTimeFormat('ja-JP', optionsDate).format(now).replace(/\//g, '/');
    timeTextObj.textContent = new Intl.DateTimeFormat('ja-JP', optionsTime).format(now);
    cityLabel.textContent = tz.split('/')[1]?.replace('_', ' ') || tz;
    const parts = new Intl.DateTimeFormat('en-US', { timeZone: tz, hour: 'numeric', minute: 'numeric', second: 'numeric', hour12: false }).formatToParts(now);
    state.currentHourFloat = parseInt(parts.find(p => p.type === 'hour').value) + parseInt(parts.find(p => p.type === 'minute').value) / 60 + parseInt(parts.find(p => p.type === 'second').value) / 3600;
}

function initEnvironment() {
    state.stars = [];
    for(let i=0; i<150; i++) { state.stars.push(new Star(state.width, state.height, Math.random() < 0.05)); }
    state.moon = new Moon(state.width, state.height); state.aurora = null; state.constellation = null; state.rainbow = null;
}

function setupUIHiding() {
    // ターゲットとなるUI要素を取得（時計部分のみ）
    // ボタン類は除外して、マウスを乗せても消えないようにする
    const targets = [
        dateTextObj,
        timeTextObj,
        cityLabel
    ].filter(el => el !== null);

    // マウス移動イベントで判定を行う
    window.addEventListener('mousemove', (e) => {
        let isHoveringUI = false;
        const padding = 20; // 判定範囲に少し余裕を持たせる

        for (const el of targets) {
            const rect = el.getBoundingClientRect();
            // 要素が表示されている(幅がある)場合のみ判定
            if (rect.width > 0 &&
                e.clientX >= rect.left - padding &&
                e.clientX <= rect.right + padding &&
                e.clientY >= rect.top - padding &&
                e.clientY <= rect.bottom + padding
            ) {
                isHoveringUI = true;
                break;
            }
        }

        if (isHoveringUI) {
            body.classList.add('ui-hidden');
        } else {
            body.classList.remove('ui-hidden');
        }
    });
}

function setupDebugMenu() {
    const debugContainer = document.getElementById('debug-buttons');
    debugContainer.innerHTML = '';

    const addBirds = (count, pattern) => {
        const isN = state.currentHourFloat < 6 || state.currentHourFloat >= 18;
        state.entities.push(...spawnBirdFlock(state.width, state.height, isN, count, pattern));
    };

    const events = [
        { label: "天気: 晴れ", action: () => setWeather('clear') },
        { label: "天気: 雨", action: () => setWeather('rain') },
        { label: "天気: 雪", action: () => setWeather('snow') },
        { label: "花火大会", action: () => state.entities.push(new FireworksDisplay(state.width, state.height)) },
        { label: "虹", action: () => state.rainbow = new Rainbow(state.width, state.height) },
        { label: "流星群", action: () => state.entities.push(new MeteorShower(state.width, state.height)) },
        { label: "雲 (ハート確定)", action: () => state.entities.push(new Cloud(state.width, state.height, true)) },
        // --- 鳥 ---
        { label: "鳥: 1羽 (乱)", action: () => addBirds(1, 'scattered') },
        { label: "鳥: 5羽 (乱)", action: () => addBirds(5, 'scattered') },
        { label: "鳥: V字 (5羽)", action: () => addBirds(5, 'v_shape') },
        // ----------
        { label: "飛行機 (円)", action: () => state.entities.push(new CircleSkywriting(state.width, state.height)) },
        { label: "飛行機 (昼)", action: () => state.entities.push(new Airplane(state.width, state.height)) },
        { label: "飛行機 (夜)", action: () => state.entities.push(new NightAirplane(state.width, state.height)) },
        { label: "流れ星", action: () => state.entities.push(new ShootingStar(state.width, state.height)) },
        { label: "オーロラ", action: () => state.aurora = new Aurora(state.width, state.height) },
        { label: "ホタル", action: () => { const c = 3 + Math.floor(Math.random() * 3); for(let i=0; i<c; i++) state.entities.push(new Firefly(state.width, state.height)); } },
        { label: "雷", action: () => state.entities.push(new Lightning(state.width, state.height)) },
        { label: "12星座", action: () => state.constellation = new Constellation(state.width, state.height) },
        { label: "動物 (ねこ)", action: () => state.entities.push(new GroundAnimal(state.width, state.height, 'cat')) },
        { label: "動物 (たぬき)", action: () => state.entities.push(new GroundAnimal(state.width, state.height, 'tanuki')) },
        { label: "動物 (きつね)", action: () => state.entities.push(new GroundAnimal(state.width, state.height, 'fox')) },
        { label: "住人: 夫婦(散歩)", action: () => state.house.spawnGroup('couple_walk') },
        { label: "住人: 親子(散歩)", action: () => state.house.spawnGroup('parent_child_walk') },
        { label: "住人: 夫婦(キス)", action: () => state.house.spawnCoupleKiss() }
    ];
    events.forEach(evt => {
        const btn = document.createElement('button');
        btn.className = 'debug-btn'; btn.textContent = evt.label;
        btn.onclick = () => { evt.action(); document.getElementById('settings-modal').classList.add('hidden'); };
        debugContainer.appendChild(btn);
    });
}

function setWeather(type) {
    state.weather = type;
    if (type === 'clear') state.precipitations = [];
    else if (type === 'rain' || type === 'snow') {
        for(let i=0; i<100; i++) state.precipitations.push(new Precipitation(state.width, state.height, type));
    }
}

// --- クラス定義 ---
class Entity { constructor() { this.alive = true; } update(dt) {} draw(ctx) {} }

// 流星群クラス
class MeteorShower extends Entity {
    constructor(w, h) {
        super();
        this.w = w; this.h = h;
        this.duration = 5 + Math.random() * 5; // 5〜10秒続く
        this.spawnTimer = 0;
    }
    update(dt) {
        this.duration -= dt;
        if(this.duration <= 0) this.alive = false;
        
        this.spawnTimer -= dt;
        if(this.spawnTimer <= 0) {
            // 流れ星を生成
            state.entities.push(new ShootingStar(this.w, this.h));
            // 次の生成までの時間（0.1〜0.4秒間隔で連射）
            this.spawnTimer = 0.1 + Math.random() * 0.3;
        }
    }
    draw(ctx) {}
}

// 地上の動物クラス（ねこ・たぬき・きつね）
class GroundAnimal extends Entity {
    constructor(w, h, typeOverride) {
        super();
        const types = ['cat', 'tanuki', 'fox'];
        this.type = typeOverride || types[Math.floor(Math.random() * types.length)];
        this.direction = Math.random() < 0.5 ? 1 : -1; // 1:右へ, -1:左へ
        
        this.scale = 1.0;
        if(this.type === 'tanuki') this.scale = 1.1;
        if(this.type === 'fox') this.scale = 1.2;

        // 出現位置
        this.x = this.direction === 1 ? -50 : w + 50;
        this.y = h * 0.7 + Math.random() * h * 0.15;
        
        this.baseSpeed = 30 + Math.random() * 20; 
        this.currentSpeed = this.baseSpeed;
        this.animTime = 0;
        
        // 行動管理 (walk, stop, turn)
        this.actionState = 'walk';
        this.actionTimer = Math.random() * 3 + 2; 

        // ねこの色ランダム
        if (this.type === 'cat') {
            const r = Math.random();
            if(r < 0.33) this.catColor = 'white';
            else if(r < 0.66) this.catColor = 'black';
            else this.catColor = 'calico'; 
        }
    }
    update(dt) {
        // 行動AI
        this.actionTimer -= dt;
        if (this.actionTimer <= 0) {
            const r = Math.random();
            if (this.actionState === 'walk') {
                if (r < 0.4) {
                    this.actionState = 'stop';
                    this.actionTimer = 1 + Math.random() * 2;
                } else if (r < 0.6) {
                    // 方向転換
                    this.actionState = 'turn';
                    this.actionTimer = 0.5;
                } else {
                    // 歩き続ける
                    this.actionTimer = 2 + Math.random() * 3;
                }
            } else if (this.actionState === 'stop') {
                this.actionState = 'walk';
                this.actionTimer = 2 + Math.random() * 4;
                // 停止後は元の進行方向に戻る確率高めだがランダム
                if(Math.random() < 0.2) this.direction *= -1;
            } else if (this.actionState === 'turn') {
                this.direction *= -1;
                this.actionState = 'walk';
                this.actionTimer = 2 + Math.random() * 3;
            }
        }

        if (this.actionState === 'walk') {
            this.x += this.baseSpeed * this.direction * dt;
            this.animTime += dt * 10;
        } else {
            // stop中はアニメーションしない、またはゆっくり
            this.animTime += dt * 2; 
        }
        
        // 画面外判定（かなり外に出たら消す）
        if (this.x > state.width + 200 || this.x < -200) this.alive = false;
    }
    draw(ctx) {
        ctx.save();
        ctx.translate(this.x, this.y);
        if (this.direction === -1) {
            ctx.scale(-1, 1); 
        }
        
        // 上下に少し弾むアニメーション
        const bounce = (this.actionState === 'walk') ? Math.abs(Math.sin(this.animTime)) * 3 : 0;
        ctx.translate(0, -bounce);

        if (this.type === 'cat') this.drawCat(ctx);
        else if (this.type === 'tanuki') this.drawTanuki(ctx);
        else if (this.type === 'fox') this.drawFox(ctx);
        
        ctx.restore();
    }
    drawCat(ctx) {
        const s = this.scale;
        let mainColor = '#FFF';
        if(this.catColor === 'black') mainColor = '#333';
        if(this.catColor === 'calico') mainColor = '#FFF';

        ctx.fillStyle = mainColor;
        // 体
        ctx.beginPath(); ctx.ellipse(0, -10*s, 12*s, 8*s, 0, 0, Math.PI*2); ctx.fill();
        // 頭
        ctx.beginPath(); ctx.arc(8*s, -18*s, 7*s, 0, Math.PI*2); ctx.fill();
        // 耳
        ctx.beginPath();
        ctx.moveTo(6*s, -23*s); ctx.lineTo(3*s, -28*s); ctx.lineTo(9*s, -24*s);
        ctx.moveTo(10*s, -24*s); ctx.lineTo(13*s, -28*s); ctx.lineTo(12*s, -22*s);
        ctx.fill();
        // 尻尾
        ctx.strokeStyle = mainColor; ctx.lineWidth = 3*s; ctx.lineCap = 'round';
        ctx.beginPath(); ctx.moveTo(-10*s, -10*s); ctx.quadraticCurveTo(-15*s, -20*s, -12*s, -25*s); ctx.stroke();
        // 足
        ctx.fillStyle = mainColor;
        const legOffset = Math.sin(this.animTime)*3;
        ctx.fillRect(-5*s + legOffset, -5*s, 3*s, 6*s);
        ctx.fillRect(5*s - legOffset, -5*s, 3*s, 6*s);
        // 三毛模様
        if(this.catColor === 'calico') {
            ctx.fillStyle = '#D2691E'; ctx.beginPath(); ctx.arc(0, -12*s, 4*s, 0, Math.PI*2); ctx.fill();
            ctx.fillStyle = '#333'; ctx.beginPath(); ctx.arc(6*s, -20*s, 2*s, 0, Math.PI*2); ctx.fill();
        }
    }
    drawTanuki(ctx) {
        const s = this.scale;
        const brown = '#8D6E63'; const darkBrown = '#5D4037';
        ctx.fillStyle = brown;
        ctx.beginPath(); ctx.ellipse(0, -10*s, 14*s, 10*s, 0, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = '#EFEBE9';
        ctx.beginPath(); ctx.ellipse(0, -8*s, 6*s, 5*s, 0, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = brown;
        ctx.beginPath(); ctx.arc(10*s, -15*s, 8*s, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = darkBrown;
        ctx.beginPath(); ctx.ellipse(12*s, -16*s, 3*s, 2*s, 0, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = brown;
        ctx.beginPath(); ctx.arc(6*s, -20*s, 3*s, 0, Math.PI*2); ctx.fill();
        ctx.beginPath(); ctx.arc(14*s, -20*s, 3*s, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = brown;
        ctx.beginPath(); ctx.ellipse(-14*s, -10*s, 8*s, 4*s, -0.5, 0, Math.PI*2); ctx.fill();
        ctx.fillStyle = darkBrown;
        const legOffset = Math.sin(this.animTime)*3;
        ctx.fillRect(-4*s + legOffset, -4*s, 3*s, 5*s);
        ctx.fillRect(4*s - legOffset, -4*s, 3*s, 5*s);
    }
    drawFox(ctx) {
        const s = this.scale;
        const foxColor = '#D2691E'; // オレンジっぽい茶色
        const tipColor = '#FFF';
        
        // 体
        ctx.fillStyle = foxColor;
        ctx.beginPath(); ctx.ellipse(0, -10*s, 13*s, 7*s, 0, 0, Math.PI*2); ctx.fill();
        
        // 頭 (少し尖らせる)
        ctx.beginPath();
        ctx.moveTo(8*s, -12*s);
        ctx.lineTo(18*s, -14*s); // 鼻先
        ctx.lineTo(8*s, -18*s);
        ctx.fill();
        ctx.beginPath(); ctx.arc(8*s, -15*s, 6*s, 0, Math.PI*2); ctx.fill();

        // 耳 (大きく尖る)
        ctx.beginPath();
        ctx.moveTo(4*s, -18*s); ctx.lineTo(2*s, -26*s); ctx.lineTo(7*s, -20*s); 
        ctx.moveTo(9*s, -20*s); ctx.lineTo(14*s, -26*s); ctx.lineTo(12*s, -18*s);
        ctx.fill();

        // 尻尾 (大きくてふさふさ)
        ctx.beginPath();
        ctx.ellipse(-14*s, -12*s, 10*s, 5*s, -0.3, 0, Math.PI*2);
        ctx.fill();
        // 尻尾の先（白）
        ctx.fillStyle = tipColor;
        ctx.beginPath();
        ctx.arc(-22*s, -9*s, 3*s, 0, Math.PI*2);
        ctx.fill();

        // 足
        ctx.fillStyle = '#3E2723'; // 足先は黒っぽい
        const legOffset = Math.sin(this.animTime)*3;
        ctx.fillRect(-5*s + legOffset, -5*s, 2.5*s, 7*s);
        ctx.fillRect(5*s - legOffset, -5*s, 2.5*s, 7*s);
    }
}

class Precipitation extends Entity {
    constructor(w, h, type) {
        super(); this.w = w; this.h = h; this.type = type;
        this.x = Math.random() * w; this.y = Math.random() * h; 
        this.speedY = type === 'rain' ? 600 + Math.random() * 200 : 50 + Math.random() * 30;
        this.speedX = type === 'rain' ? -50 + Math.random() * 20 : Math.random() * 40 - 20;
        this.size = type === 'rain' ? 20 + Math.random() * 10 : 2 + Math.random() * 3;
        this.osc = Math.random() * Math.PI;
    }
    update(dt) {
        this.y += this.speedY * dt; this.x += this.speedX * dt;
        if (this.type === 'snow') { this.osc += dt*2; this.x += Math.sin(this.osc)*0.5; }
        if (this.y > this.h) { this.y = -20; this.x = Math.random() * this.w; }
    }
    draw(ctx) {
        if (this.type === 'rain') {
            ctx.strokeStyle = 'rgba(200, 220, 255, 0.5)'; ctx.lineWidth = 1;
            ctx.beginPath(); ctx.moveTo(this.x, this.y); ctx.lineTo(this.x + this.speedX*0.1, this.y + this.size); ctx.stroke();
        } else {
            ctx.fillStyle = 'rgba(255, 255, 255, 0.8)';
            ctx.beginPath(); ctx.arc(this.x, this.y, this.size, 0, Math.PI*2); ctx.fill();
        }
    }
}

class Lightning extends Entity {
    constructor(w, h) {
        super();
        this.w = w; this.h = h;
        this.life = 0.15 + Math.random() * 0.2; 
        this.x = Math.random() * w;
        this.points = [];
        let cx = this.x, cy = 0;
        while(cy < h * 0.8) {
            cy += 10 + Math.random() * 20;
            cx += (Math.random() - 0.5) * 80;
            this.points.push({x: cx, y: cy});
        }
    }
    update(dt) {
        this.life -= dt;
        if (this.life <= 0) this.alive = false;
    }
    draw(ctx) {
        const a = Math.min(1, this.life * 5);
        ctx.fillStyle = `rgba(255, 255, 255, ${a * 0.3})`;
        ctx.fillRect(0, 0, this.w, this.h);
        ctx.strokeStyle = `rgba(255, 255, 220, ${a})`;
        ctx.lineWidth = 2;
        ctx.shadowColor = '#fff';
        ctx.shadowBlur = 10;
        ctx.beginPath();
        ctx.moveTo(this.x, 0);
        this.points.forEach(p => ctx.lineTo(p.x, p.y));
        ctx.stroke();
        ctx.shadowBlur = 0;
    }
}

class FireworksDisplay extends Entity {
    constructor(w, h) {
        super(); this.w = w; this.h = h; this.duration = 10 + Math.random() * 50; 
        this.timer = 0; this.nextLaunch = 0;
    }
    update(dt) {
        this.timer += dt; if(this.timer > this.duration) this.alive = false;
        this.nextLaunch -= dt;
        if(this.nextLaunch <= 0) {
            state.entities.push(new Firework(this.w, this.h));
            this.nextLaunch = 0.5 + Math.random() * 2.0;
        }
    }
    draw(ctx) {}
}

class Firework extends Entity {
    constructor(w, h) {
        super(); this.w = w; this.h = h;
        this.x = Math.random() * w; this.y = h;
        this.targetY = h * 0.1 + Math.random() * h * 0.4;
        this.speed = 400 + Math.random() * 200;
        this.color = `hsl(${Math.random()*360}, 100%, 60%)`;
        this.phase = 'rise'; this.particles = [];
    }
    update(dt) {
        if (this.phase === 'rise') {
            this.y -= this.speed * dt; this.speed *= 0.98;
            if (this.y <= this.targetY || this.speed < 50) { this.phase = 'explode'; this.createParticles(); }
        } else {
            let allDead = true;
            this.particles.forEach(p => { p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 80 * dt; p.life -= dt; if (p.life > 0) allDead = false; });
            if (allDead) this.alive = false;
        }
    }
    createParticles() {
        const count = 40 + Math.random() * 40;
        for(let i=0; i<count; i++) {
            const a = Math.random() * Math.PI * 2; const s = 50 + Math.random() * 150;
            this.particles.push({ x: this.x, y: this.y, vx: Math.cos(a)*s, vy: Math.sin(a)*s, life: 1.0+Math.random() });
        }
    }
    draw(ctx) {
        if (this.phase === 'rise') { ctx.fillStyle = '#fff'; ctx.fillRect(this.x, this.y, 2, 8); } 
        else {
            ctx.fillStyle = this.color;
            this.particles.forEach(p => { if (p.life > 0) { ctx.globalAlpha = p.life; ctx.beginPath(); ctx.arc(p.x, p.y, 2, 0, Math.PI*2); ctx.fill(); ctx.globalAlpha = 1; } });
        }
    }
}

class Rainbow extends Entity {
    constructor(w, h) {
        super(); this.w = w; this.h = h; this.timer = 0; this.duration = 20; this.alpha = 0;
        this.cy = h + 50; 
    }
    update(dt) {
        this.timer += dt;
        if(this.timer < 2) this.alpha = this.timer / 2;
        else if(this.timer > 18) this.alpha = (20 - this.timer) / 2;
        else this.alpha = 1;
        if(this.timer > this.duration) this.alive = false;
    }
    draw(ctx) {
        ctx.save();
        ctx.globalAlpha = this.alpha * 0.2;
        const cx = this.w / 2;
        const cy = this.cy;
        const r = Math.min(this.w, this.h) * 0.9;
        ['red','orange','yellow','green','blue','indigo','violet'].forEach((c, i) => {
            ctx.beginPath(); ctx.arc(cx, cy, r - i*15, Math.PI, 0); ctx.strokeStyle = c; ctx.lineWidth = 15; ctx.stroke();
        });
        ctx.restore();
    }
}

class ContrailParticle extends Entity {
    constructor(x, y) { super(); this.x = x; this.y = y; this.age = 0; this.maxAge = 12 + Math.random() * 4; this.size = 2 + Math.random() * 2; }
    update(dt) { this.age += dt; if (this.age > this.maxAge) this.alive = false; this.size += dt * 0.3; this.y += dt * 1; }
    draw(ctx) { const a = Math.max(0, 1 - this.age / this.maxAge) * 0.6; ctx.fillStyle = `rgba(255, 255, 255, ${a})`; ctx.beginPath(); ctx.arc(this.x, this.y, this.size, 0, Math.PI*2); ctx.fill(); }
}

class House {
    constructor(x, y) {
        this.x = x; this.y = y; this.scale = 0.8;
        this.doorOpen = 0; this.residents = [];
        this.silhouetteTimer = 0; this.silhouetteType = 0;
        this.isLightsOn = false;
        // 生活リズムの設定
        this.setDailyRoutine();
    }
    setDailyRoutine() {
        // 寝る時間: 21時〜24時の間
        this.bedTime = 21 + Math.random() * 3;
        // 起きる時間: 4時〜6時の間
        this.wakeTime = 4 + Math.random() * 2;
    }
    update(dt, isNight) {
        const hF = state.currentHourFloat;
        
        // 電気の点灯管理
        this.isLightsOn = false;
        // 夕方(17時以降)かつ寝る時間前
        if (hF >= 17 && hF < this.bedTime) this.isLightsOn = true;
        // または、起きる時間以降かつ朝(8時前)
        if (hF >= this.wakeTime && hF < 8) this.isLightsOn = true;

        // 住人出現ロジック:
        // 基本的には昼間(!isNight)のみ出現。ただし花火大会中は夜でもOK。
        const hasFireworks = state.entities.some(e => e instanceof FireworksDisplay);
        const canSpawn = !isNight || hasFireworks;

        if (canSpawn && this.residents.length === 0 && Math.random() < 0.0001) { this.spawnResidents(); }
        
        // 人影: 夜間で、かつ電気がついている時のみ出現
        if (isNight && this.isLightsOn && this.residents.length === 0 && this.silhouetteTimer <= 0 && Math.random() < 0.0002) { this.triggerSilhouette(); }
        if (this.silhouetteTimer > 0) this.silhouetteTimer -= dt;

        this.residents.forEach(r => r.update(dt));
        this.residents = this.residents.filter(r => r.alive);
        if (this.residents.length === 0 && this.doorOpen > 0) { this.doorOpen = Math.max(0, this.doorOpen - dt * 2); }
    }
    triggerSilhouette() { this.silhouetteType = Math.floor(Math.random() * 3) + 1; this.silhouetteTimer = 5 + Math.random() * 10; }
    spawnResidents() {
        const rand = Math.random();
        if (rand < 0.3) { this.spawnGroup('parent_solo'); } 
        else if (rand < 0.5) { this.spawnGroup('child_solo'); } 
        else if (rand < 0.7) { this.spawnGroup('parent_child_walk'); } 
        else if (rand < 0.9) { this.spawnGroup('family_3'); } 
        else { this.spawnCoupleKiss(); }
    }
    spawnGroup(type) {
        this.residents = [];
        this.doorOpen = 0; 

        switch(type) {
            case 'parent_solo': this.residents.push(new Resident(this, 'parent', 'random', 0)); break;
            case 'child_solo': this.residents.push(new Resident(this, 'child', 'random', 0)); break;
            case 'couple_walk': 
                const pA = new Resident(this, 'parent', 'walkR', 0);
                const pB = new Resident(this, 'parent', 'walkL', 0); 
                pA.x = pA.doorStepX; 
                pB.x = pB.doorStepX;
                if(Math.random() < 0.5) {
                    pA.setPartner(pB, 'leader'); 
                    pB.setPartner(pA, 'follower');
                } else {
                    pB.setPartner(pA, 'leader');
                    pA.setPartner(pB, 'follower');
                }
                this.residents.push(pA, pB); 
                break;
            case 'parent_child_walk':
                const p = new Resident(this, 'parent', 'walkL', 0);
                const c = new Resident(this, 'child', 'walkL', 0);
                p.x = p.doorStepX;
                c.x = c.doorStepX;
                if (Math.random() < 0.5) {
                    p.setPartner(c, 'leader');
                    c.setPartner(p, 'follower');
                } else {
                    c.setPartner(p, 'leader');
                    p.setPartner(c, 'follower');
                }
                this.residents.push(p, c);
                break;
            case 'family_3':
                this.residents.push(new Resident(this, 'parent', 'walkR', 0)); 
                this.residents.push(new Resident(this, 'parent', 'walkL', -15)); 
                this.residents.push(new Resident(this, 'child', 'jump', -30));
                break;
        }
    }
    spawnCoupleKiss() {
        this.residents = [];
        this.doorOpen = 0;
        const meetingPointX = state.width * 0.1 + Math.random() * state.width * 0.8;
        const p1 = new Resident(this, 'parent', 'kiss_left', 0);
        const p2 = new Resident(this, 'parent', 'kiss_right', 0);
        p1.targetX = meetingPointX + 6;
        p2.targetX = meetingPointX - 6;
        p1.setPartner(p2, 'leader');
        p2.setPartner(p1, 'follower');
        this.residents.push(p1, p2);
    }
    forceSpawn(type, action) { this.residents.push(new Resident(this, type, action, 0)); }
    draw(ctx, isNight) {
        const s = this.scale; const x = this.x; const y = this.y;
        ctx.fillStyle = isNight ? '#2c1e18' : '#e0e0e0'; ctx.fillRect(x - 40*s, y - 40*s, 80*s, 40*s);
        ctx.fillStyle = isNight ? '#1a100c' : '#a52a2a'; ctx.beginPath(); ctx.moveTo(x - 50*s, y - 40*s); ctx.lineTo(x, y - 70*s); ctx.lineTo(x + 50*s, y - 40*s); ctx.fill();
        
        let winColor = '#87CEEB'; 
        if (isNight) {
            if (this.isLightsOn) {
                winColor = 'rgba(255, 230, 100, 0.9)';
            } else {
                winColor = '#1a100c';
            }
        }

        ctx.save(); ctx.fillStyle = winColor;
        if (isNight && this.isLightsOn) { ctx.shadowColor = "orange"; ctx.shadowBlur = 15; }
        
        const drawWin = (wx, wy, shadow) => {
            ctx.fillRect(wx, wy, 15*s, 15*s);
            if (isNight && this.isLightsOn && shadow && this.silhouetteTimer > 0) {
                ctx.shadowBlur = 0; ctx.fillStyle = 'rgba(44, 30, 24, 0.6)';
                ctx.beginPath(); ctx.arc(wx + 7.5*s, wy + 8*s, 3.5*s, 0, Math.PI*2); ctx.fill();
                ctx.beginPath(); ctx.arc(wx + 7.5*s, wy + 15*s, 5*s, Math.PI, 0); ctx.fill();
                ctx.fillStyle = winColor; 
                if(isNight) { ctx.shadowColor = "orange"; ctx.shadowBlur = 15; }
            }
        };
        drawWin(x - 30*s, y - 30*s, (this.silhouetteType===1 || this.silhouetteType===3));
        drawWin(x + 15*s, y - 30*s, (this.silhouetteType===2 || this.silhouetteType===3));
        ctx.restore();
        const doorW = 20*s; const doorH = 28*s; const doorX = x - 5*s; const doorY = y - doorH;
        ctx.fillStyle = '#111'; ctx.fillRect(doorX, doorY, doorW, doorH);
        ctx.fillStyle = isNight ? '#3e2723' : '#8D6E63'; ctx.fillRect(doorX, doorY, doorW * (1 - this.doorOpen * 0.8), doorH);
    }
}

class Resident {
    constructor(house, type, action, offsetX) {
        this.house = house; this.type = type; this.action = action; 
        this.scale = type === 'child' ? 0.7 : 1.1;
        this.x = house.x + 5 + offsetX; this.baseY = house.y; this.y = this.baseY; 
        this.doorStepX = house.x + 5; 
        this.insideX = house.x + 10;
        this.partner = null;
        this.role = null; 
        
        if (action === 'random') {
             this.action = (Math.random() < 0.3) ? 'jump' : (Math.random()<0.5 ? 'walkL' : 'walkR');
        }
        if (this.action === 'walkL') this.targetX = this.x - (100 + Math.random() * 300);
        else if (this.action === 'walkR') this.targetX = this.x + (100 + Math.random() * 300);
        else if (this.action.startsWith('kiss')) { /* target is set by house */ }
        else this.targetX = this.x - 30;

        const minWalkX = state.width * 0.15;
        const maxWalkX = state.width * 0.88;
        if (this.targetX < minWalkX) this.targetX = minWalkX;
        if (this.targetX > maxWalkX) this.targetX = maxWalkX;

        this.state = 0; this.timer = 0; this.alive = true; this.animCycle = 0; this.isVisible = true;
        this.facingLeft = true; 
        this.handHoldingDist = 15; // 15pxに設定
        this.wantsToWave = Math.random() < 0.05; // 5%の確率で手を振る
        this.waveTimer = 0;
    }
    setPartner(partner, role) {
        this.partner = partner;
        this.role = role;
    }
    update(dt) {
        this.animCycle += dt * 10;
        switch(this.state) {
            case 0: this.house.doorOpen += dt * 2; if(this.house.doorOpen >= 1) { this.house.doorOpen = 1; this.state = 1; } break;
            case 1: this.x -= 20 * dt; if (this.x < this.doorStepX) { this.x = this.doorStepX; this.state = 2; } break;
            case 2: this.house.doorOpen -= dt * 2; if(this.house.doorOpen <= 0) { this.house.doorOpen = 0; this.state = 3; } break;
            case 3: 
                // 行きの移動
                if (this.role === 'follower' && this.partner) {
                    const diffX = this.partner.x - this.x;
                    const dist = Math.abs(diffX);
                    const dirToLeader = Math.sign(diffX);
                    
                    this.facingLeft = this.partner.facingLeft;

                    // 距離が開いたら、紐で引っ張られるように強制移動
                    if (dist > this.handHoldingDist) {
                        this.x = this.partner.x - (dirToLeader * this.handHoldingDist);
                    }
                    // リーダーが目的地に着いたら完了
                    if(this.partner.state >= 4) {
                        this.state = 4;
                        if(this.action.startsWith('kiss')) this.timer = 3; 
                        else {
                            // 花火大会中は長く立ち止まる
                            const hasFireworks = state.entities.some(e => e instanceof FireworksDisplay);
                            this.timer = hasFireworks ? (5 + Math.random() * 5) : (Math.random() * 3);
                        }
                    }
                } else {
                    const dir = Math.sign(this.targetX - this.x); 
                    this.x += dir * 20 * dt; 
                    this.facingLeft = (dir < 0);
                    if(Math.abs(this.x - this.targetX) < 2) { 
                        this.x = this.targetX; this.state = 4; 
                        if(this.action.startsWith('kiss')) this.timer = 3; 
                        else {
                            const hasFireworks = state.entities.some(e => e instanceof FireworksDisplay);
                            this.timer = hasFireworks ? (5 + Math.random() * 5) : (Math.random() * 3);
                        }
                    }
                }
                break;
            case 4: // Action
                if (this.action === 'jump') {
                    this.y = this.baseY - Math.abs(Math.sin(this.animCycle * 0.8)) * 15 * this.scale;
                } else if (this.action === 'exercise') {
                    this.y = this.baseY + Math.max(0, Math.sin(this.animCycle * 0.5)) * 5 * this.scale;
                } else if (this.action.startsWith('kiss')) {
                    this.facingLeft = (this.action === 'kiss_left');
                    if (this.role === 'follower' && this.partner) {
                         const center = (this.targetX + this.partner.targetX) / 2;
                         if(this.action === 'kiss_right') this.x = center - 6;
                         else this.x = center + 6;
                    }
                    if (this.timer > 1.5 && this.timer < 1.6 && this.action === 'kiss_left') {
                        const centerX = this.x - 6;
                        const heartY = this.y - 40 * this.scale;
                        state.entities.push(new LoveEffect(centerX, heartY));
                    }
                }
                this.timer -= dt; 
                if(this.timer <= 0) { 
                    this.y = this.baseY; 
                    this.state = 5; 
                } break;
            case 5: 
                // 帰りの移動
                if (this.role === 'follower' && this.partner) {
                    const diffX = this.partner.x - this.x;
                    const dist = Math.abs(diffX);
                    const dirToLeader = Math.sign(diffX);

                    this.facingLeft = this.partner.facingLeft;
                    this.y = this.baseY;

                    if (dist > this.handHoldingDist) {
                        this.x = this.partner.x - (dirToLeader * this.handHoldingDist);
                    }

                    // リーダーが次の状態(Wave待機 or ドア開き)へ移行したら追従
                    if(this.partner.state > 5) {
                         this.state = this.partner.state; 
                         this.waveTimer = this.partner.waveTimer;
                    }
                } else {
                    const dirR = Math.sign(this.doorStepX - this.x); 
                    this.x += dirR * 20 * dt; this.y = this.baseY; this.facingLeft = (dirR < 0);
                    if(Math.abs(this.x - this.doorStepX) < 2) { 
                        this.x = this.doorStepX; 
                        
                        // 確率で手を振るアクション (State 10) へ移行
                        if (this.wantsToWave) {
                            this.state = 10;
                            this.waveTimer = 2.0; // 2秒間手を振る
                        } else {
                            this.state = 6; 
                        }
                    } 
                }
                break;
            case 10: // Waving at user
                this.waveTimer -= dt;
                // ユーザーの方を向く（正面向きの描画ロジックがないため、とりあえず停止して手を振る）
                if (this.waveTimer <= 0) {
                    this.state = 6;
                }
                break;
            case 6: this.house.doorOpen += dt * 2; if(this.house.doorOpen >= 1) { this.house.doorOpen = 1; this.state = 7; } break;
            case 7: 
                this.x += 20 * dt; 
                if(this.x > this.insideX) { 
                    this.isVisible = false; 
                    if (this.role === 'leader' && this.partner) {
                        this.alive = false;
                    } else {
                        this.state = 8; 
                    }
                } 
                break;
            case 8: this.house.doorOpen -= dt * 2; if(this.house.doorOpen <= 0) { this.house.doorOpen = 0; this.alive = false; } break;
        }
    }
    draw(ctx) {
        if (!this.isVisible) return;
        if (this.state === 0 && this.house.doorOpen < 0.3) return;
        ctx.save(); ctx.strokeStyle = '#fff'; ctx.lineWidth = 2 * this.scale;
        const h = 20 * this.scale;
        const isMoving = (this.state===1 || this.state===3 || this.state===5 || this.state===7);
        const isActing = (this.state===4);
        const isWaving = (this.state===10); // 手を振っている状態

        let legMove = isMoving ? Math.sin(this.animCycle) * 4 * this.scale : 0;
        let lx=this.x, ly=this.y, rx=this.x, ry=this.y, hy=this.y-h, by=this.y-h*0.4;

        if(isActing && this.action==='exercise') { const s=Math.max(0,Math.sin(this.animCycle*0.5)); hy+=s*2; by+=s*4; lx-=s*2; ly-=s*2; rx+=s*2; ry-=s*2; }
        else if(isActing && this.action==='jump') { ly-=3*this.scale; ry-=3*this.scale; }
        else if(isMoving) { lx-=legMove; rx+=legMove; }
        else { lx-=2*this.scale; rx+=2*this.scale; }

        ctx.beginPath();
        ctx.arc(this.x, hy, 3.5 * this.scale, 0, Math.PI*2);
        ctx.moveTo(this.x, hy+3.5*this.scale); ctx.lineTo(this.x, by);
        ctx.moveTo(this.x, by); ctx.lineTo(lx, ly); ctx.moveTo(this.x, by); ctx.lineTo(rx, ry);

        const isHoldingHands = this.partner && (this.state === 3 || this.state === 5);
        
        if (isWaving) {
            // 手を振る描画 (片手を高く上げる)
            const armY = hy + 8 * this.scale;
            const shoulderY = hy + 5 * this.scale;
            const waveOffset = Math.sin(this.animCycle * 2) * 5 * this.scale;
            
            // 左手（下げる）
            ctx.moveTo(this.x, shoulderY); ctx.lineTo(this.x - 4*this.scale, armY);
            // 右手（上げて振る）
            ctx.moveTo(this.x, shoulderY); 
            ctx.lineTo(this.x + 6*this.scale + waveOffset, shoulderY - 10*this.scale);
        } else if (isActing && this.action.startsWith('kiss')) {
             const reach = this.facingLeft ? -3*this.scale : 3*this.scale;
             ctx.moveTo(this.x, hy+5*this.scale); ctx.lineTo(this.x + reach, hy+10*this.scale); 
             ctx.moveTo(this.x, hy+5*this.scale); ctx.lineTo(this.x - reach/2, hy+12*this.scale); 
        } else if (isHoldingHands) {
            const armY = hy + 8 * this.scale;
            const shoulderY = hy + 5 * this.scale;
            const handX = (this.x + this.partner.x) / 2;
            const baseHandY = (shoulderY + (this.partner.y - 20 * this.partner.scale + 5 * this.partner.scale)) / 2 + 2; 
            const handY = baseHandY + Math.sin(this.animCycle) * 3;

            let reach = 0;
            if (this.role === 'leader') {
                reach = this.facingLeft ? 4*this.scale : -4*this.scale;
            } else {
                reach = this.facingLeft ? -4*this.scale : 4*this.scale;
            }

            // つなぐ手
            ctx.moveTo(this.x, shoulderY); ctx.lineTo(handX, handY);
            
            // 振る手
            const freeArm = Math.cos(this.animCycle)*2*this.scale;
            ctx.moveTo(this.x, shoulderY); ctx.lineTo(this.x - reach, armY + freeArm);
        } else {
             const arm = isMoving ? Math.cos(this.animCycle)*2*this.scale : 0;
             ctx.moveTo(this.x, hy+5*this.scale); ctx.lineTo(this.x-4*this.scale, hy+8*this.scale+arm);
             ctx.moveTo(this.x, hy+5*this.scale); ctx.lineTo(this.x+4*this.scale, hy+8*this.scale-arm);
        }
        ctx.stroke();

        // 傘の描画
        if (state.weather === 'rain' || state.weather === 'snow') {
            const umbrellaY = hy - 12 * this.scale;
            ctx.strokeStyle = '#333';
            ctx.lineWidth = 1.5;
            ctx.beginPath();
            ctx.moveTo(this.x, hy + 5 * this.scale); // 柄の持ち手付近
            ctx.lineTo(this.x, umbrellaY); // 柄の先端
            ctx.stroke();

            ctx.fillStyle = '#FF5252'; // 赤い傘
            ctx.beginPath();
            ctx.arc(this.x, umbrellaY, 14 * this.scale, Math.PI, 0); // 半円
            ctx.fill();
        }

        ctx.restore();
    }
}

class LoveEffect extends Entity {
    constructor(x, y) { super(); this.x = x; this.y = y; this.age = 0; this.maxAge = 3; }
    update(dt) { this.age += dt; this.y -= dt * 8; if(this.age > this.maxAge) this.alive = false; }
    draw(ctx) {
        const a = Math.max(0, 1 - this.age / this.maxAge);
        ctx.save(); ctx.fillStyle = `rgba(255, 100, 150, ${a})`; ctx.translate(this.x, this.y);
        const s = 1.0 + Math.sin(this.age * 5) * 0.2; 
        ctx.scale(s, s * 0.8);
        ctx.beginPath();
        ctx.moveTo(0, -2.5); ctx.bezierCurveTo(2.5, -7.5, 7.5, -2.5, 0, 5); ctx.bezierCurveTo(-7.5, -2.5, -2.5, -7.5, 0, -2.5);
        ctx.fill(); ctx.restore();
    }
}

class CircleSkywriting extends Entity {
    constructor(w, h) {
        super(); this.w = w; this.h = h; this.centerX = w/2; this.centerY = h*0.2; this.radius = Math.min(w,h)*0.12;
        this.plane = { x: -100, y: this.centerY+this.radius, angle: 0 }; this.phase = 'approach'; this.circleT = 0; this.speed = 150;
    }
    update(dt) {
        if (this.phase === 'approach') {
            if (this.plane.x < this.centerX) this.plane.x += this.speed * dt; else { this.phase = 'drawing'; this.circleT = Math.PI/2; }
            state.entities.push(new ContrailParticle(this.plane.x, this.plane.y));
        } else if (this.phase === 'drawing') {
            this.circleT += dt * (this.speed / this.radius);
            if (this.circleT > Math.PI * 2.5) this.phase = 'leave';
            else {
                const th = this.circleT - Math.PI/2; 
                const nx = this.centerX + this.radius * Math.sin(th); const ny = this.centerY + this.radius * Math.cos(th);
                this.plane.angle = Math.atan2(ny - this.plane.y, nx - this.plane.x); this.plane.x = nx; this.plane.y = ny;
                state.entities.push(new ContrailParticle(this.plane.x, this.plane.y));
            }
        } else {
            this.plane.x += this.speed * dt; this.plane.angle = 0; state.entities.push(new ContrailParticle(this.plane.x, this.plane.y));
            if (this.plane.x > this.w + 200) this.alive = false;
        }
    }
    draw(ctx) {
        const hF = state.currentHourFloat; const isN = hF < 6 || hF >= 18;
        ctx.save(); ctx.translate(this.plane.x, this.plane.y); ctx.rotate(this.plane.angle); drawPlane(ctx, isN ? 'night' : 'day'); ctx.restore();
    }
}

class Airplane extends Entity {
    constructor(w, h) {
        super();
        this.y = h * 0.05 + Math.random() * h * 0.15;
        this.direction = Math.random() < 0.5 ? 1 : -1;
        this.speed = (120 + Math.random() * 30) * this.direction;
        if (this.direction === 1) { this.x = -100; } else { this.x = w + 100; }
        this.contrailTimer = 0;
        this.hasContrail = Math.random() < 0.5; 
    }
    update(dt) {
        this.x += this.speed * dt;
        if (this.hasContrail) {
            this.contrailTimer += dt;
            if (this.contrailTimer > 0.08) {
                const offset = -20 * this.direction;
                state.entities.push(new ContrailParticle(this.x + offset, this.y));
                this.contrailTimer = 0;
            }
        }
        if (this.direction === 1 && this.x > state.width + 100) this.alive = false;
        if (this.direction === -1 && this.x < -100) this.alive = false;
    }
    draw(ctx) {
        ctx.save();
        if (this.direction === -1) {
            ctx.translate(this.x, this.y); ctx.scale(-1, 1); ctx.translate(-this.x, -this.y);
        }
        ctx.translate(this.x, this.y);
        drawPlane(ctx, 'day');
        ctx.restore();
    }
}

// 共通エンティティ
class Star { constructor(w, h, isBright) { this.ix = Math.random() * w; this.iy = Math.random() * h * 0.75; this.isBright = isBright; this.sz = isBright ? 1.5 + Math.random() * 1.5 : 0.5 + Math.random() * 1.0; this.baseA = isBright ? 0.8 : 0.3 + Math.random() * 0.5; this.sp = isBright ? 0.2 : 0.5 + Math.random() * 1.5; this.tm = Math.random() * Math.PI * 2; } update(dt) { this.tm += dt * this.sp; } draw(ctx, w, h, hF) { let cx = (this.ix - (hF / 24) * w); while (cx < 0) cx += w; while (cx > w) cx -= w; const flicker = Math.sin(this.tm) * (this.isBright ? 0.2 : 0.4); const a = Math.max(0.1, Math.min(1, this.baseA + flicker)); ctx.fillStyle = `rgba(255, 255, 255, ${a})`; if (this.isBright) { ctx.shadowColor = "white"; ctx.shadowBlur = 4; } ctx.beginPath(); ctx.arc(cx, this.iy, this.sz, 0, Math.PI * 2); ctx.fill(); ctx.shadowBlur = 0; } }
const ZODIAC_DATA = [ { name: "Aries", stars: [[0,0], [20,-5], [40,5], [50,15]], lines: [[0,1], [1,2], [2,3]] }, { name: "Taurus", stars: [[0,0], [10,10], [20,5], [40,20], [40,-10]], lines: [[0,1], [1,2], [2,3], [2,4]] }, { name: "Gemini", stars: [[0,0], [10,0], [0,40], [10,40], [5,20]], lines: [[0,2], [1,3], [0,1], [2,3]] }, { name: "Cancer", stars: [[0,0], [10,10], [10,-10], [20,0], [30,0]], lines: [[0,3], [1,3], [2,3], [3,4]] }, { name: "Leo", stars: [[0,0], [10,-10], [20,-10], [30,0], [25,15], [50,20]], lines: [[0,1], [1,2], [2,3], [3,4], [3,5]] }, { name: "Virgo", stars: [[0,0], [10,10], [20,0], [30,10], [40,0], [30,20]], lines: [[0,1], [1,2], [2,3], [3,4], [2,5]] }, { name: "Libra", stars: [[0,0], [20,-10], [40,0], [20,10]], lines: [[0,1], [1,2], [1,3], [3,0]] }, { name: "Scorpio", stars: [[0,0], [10,-5], [20,0], [20,20], [10,30], [30,30]], lines: [[0,1], [1,2], [2,3], [3,4], [4,5]] }, { name: "Sagittarius", stars: [[0,0], [10,0], [20,-10], [20,10], [30,0], [40,0]], lines: [[0,1], [1,2], [1,3], [1,4], [4,5]] }, { name: "Capricorn", stars: [[0,0], [20,-10], [40,0], [20,10]], lines: [[0,1], [1,2], [2,3], [3,0]] }, { name: "Aquarius", stars: [[0,0], [10,5], [20,0], [30,5], [40,0], [10,15], [20,10], [30,15]], lines: [[0,1], [1,2], [2,3], [3,4], [5,6], [6,7]] }, { name: "Pisces", stars: [[0,0], [10,10], [20,0], [30,10], [15,5]], lines: [[0,4], [4,3]] } ];
function getZodiacIndex() { const now = new Date(); const m = now.getMonth() + 1; const d = now.getDate(); if((m==3&&d>=21)||(m==4&&d<=19))return 0; if((m==4&&d>=20)||(m==5&&d<=20))return 1; if((m==5&&d>=21)||(m==6&&d<=21))return 2; if((m==6&&d>=22)||(m==7&&d<=22))return 3; if((m==7&&d>=23)||(m==8&&d<=22))return 4; if((m==8&&d>=23)||(m==9&&d<=22))return 5; if((m==9&&d>=23)||(m==10&&d<=23))return 6; if((m==10&&d>=24)||(m==11&&d<=22))return 7; if((m==11&&d>=23)||(m==12&&d<=21))return 8; if((m==12&&d>=22)||(m==1&&d<=19))return 9; if((m==1&&d>=20)||(m==2&&d<=18))return 10; return 11; }
class Constellation extends Entity { constructor(w, h) { super(); const idx = getZodiacIndex(); const data = ZODIAC_DATA[idx]; this.stars = data.stars; this.lines = data.lines; this.baseX = w * 0.1 + Math.random() * w * 0.8; this.baseY = h * 0.1 + Math.random() * h * 0.4; this.scale = 1.5 + Math.random(); this.state = 0; this.alpha = 0; this.timer = 0; } update(dt) { switch(this.state) { case 0: this.alpha += dt * 0.5; if(this.alpha >= 1) { this.alpha = 1; this.state = 1; this.timer = 8; } break; case 1: this.timer -= dt; if(this.timer <= 0) this.state = 2; break; case 2: this.alpha -= dt * 0.5; if(this.alpha <= 0) this.alive = false; break; } } draw(ctx) { ctx.save(); ctx.translate(this.baseX, this.baseY); ctx.fillStyle = `rgba(255, 255, 255, ${this.alpha})`; ctx.shadowColor = `rgba(255, 255, 255, ${this.alpha})`; ctx.shadowBlur = 5; this.stars.forEach(p => { ctx.beginPath(); ctx.arc(p[0]*this.scale, p[1]*this.scale, 2, 0, Math.PI*2); ctx.fill(); }); ctx.shadowBlur = 0; ctx.strokeStyle = `rgba(255, 255, 255, ${this.alpha * 0.4})`; ctx.lineWidth = 1; ctx.beginPath(); this.lines.forEach(pair => { const s = this.stars[pair[0]]; const e = this.stars[pair[1]]; ctx.moveTo(s[0]*this.scale, s[1]*this.scale); ctx.lineTo(e[0]*this.scale, e[1]*this.scale); }); ctx.stroke(); ctx.restore(); } }
class Aurora extends Entity { constructor(w, h) { super(); this.w = w; this.h = h; this.colors = ['rgba(0, 255, 128, 0.15)', 'rgba(0, 150, 255, 0.1)', 'rgba(150, 0, 255, 0.1)']; this.time = 0; this.duration = 40 + Math.random() * 20; } update(dt) { this.time += dt; if (this.time > this.duration) this.alive = false; } draw(ctx) { const t = this.time * 0.2; ctx.save(); ctx.globalCompositeOperation = 'lighter'; this.colors.forEach((color, index) => { ctx.fillStyle = color; ctx.beginPath(); ctx.moveTo(0, this.h); for (let x = 0; x <= this.w; x += 40) { const noise1 = Math.sin(x * 0.003 + t + index); const noise2 = Math.cos(x * 0.01 - t * 1.5); const y = this.h * 0.2 + noise1 * 100 + noise2 * 50 - Math.sin(Math.PI * (x/this.w)) * 100; ctx.lineTo(x, y); } ctx.lineTo(this.w, this.h); ctx.fill(); }); ctx.restore(); } }
class Cloud extends Entity { constructor(w, h, forceHeart = false) { super(); this.x = -200; this.y = Math.random() * (h / 3); this.speed = 5 + Math.random() * 10; this.scale = 0.6 + Math.random() * 0.6; this.opacity = 0.5 + Math.random() * 0.3; this.isHeart = forceHeart || Math.random() < 0.01; } update(dt) { this.x += this.speed * dt; if (this.x > state.width + 200) this.alive = false; } draw(ctx) { ctx.fillStyle = `rgba(255, 255, 255, ${this.opacity})`; ctx.beginPath(); if (this.isHeart) { const s = this.scale * 2.0; ctx.moveTo(this.x, this.y - 10*s); ctx.bezierCurveTo(this.x + 20*s, this.y - 40*s, this.x + 60*s, this.y, this.x, this.y + 30*s); ctx.bezierCurveTo(this.x - 60*s, this.y, this.x - 20*s, this.y - 40*s, this.x, this.y - 10*s); } else { ctx.arc(this.x, this.y, 30 * this.scale, 0, Math.PI * 2); ctx.arc(this.x + 45 * this.scale, this.y - 10 * this.scale, 40 * this.scale, 0, Math.PI * 2); ctx.arc(this.x + 90 * this.scale, this.y, 30 * this.scale, 0, Math.PI * 2); } ctx.fill(); } }
class NightAirplane extends Entity { constructor(w, h) { super(); this.y = h * 0.05 + Math.random() * h * 0.15; this.direction = Math.random() < 0.5 ? 1 : -1; this.x = this.direction === 1 ? -100 : w + 100; this.speed = 150 * this.direction; this.bt = 0; } update(dt) { this.x += this.speed * dt; this.bt += dt; if ((this.direction === 1 && this.x > state.width + 100) || (this.direction === -1 && this.x < -100)) this.alive = false; } draw(ctx) { ctx.save(); if (this.direction === -1) { ctx.translate(this.x, this.y); ctx.scale(-1, 1); ctx.translate(-this.x, -this.y); } ctx.translate(this.x, this.y); drawPlane(ctx, 'night'); ctx.restore(); } }
class ShootingStar extends Entity { constructor(w, h) { super(); this.x = Math.random() * w; this.y = Math.random() * (h / 3); this.len = 0; this.sp = 800; this.a = Math.PI / 6 + Math.random() * 0.2; } update(dt) { this.x += Math.cos(this.a)*this.sp*dt; this.y += Math.sin(this.a)*this.sp*dt; this.len += dt*500; if(this.len>200) this.len=200; if(this.x>state.width+200||this.y>state.height) this.alive=false; } draw(ctx) { const g = ctx.createLinearGradient(this.x, this.y, this.x - Math.cos(this.a)*this.len, this.y - Math.sin(this.a)*this.len); g.addColorStop(0, 'rgba(255,255,255,1)'); g.addColorStop(1, 'rgba(255,255,255,0)'); ctx.strokeStyle = g; ctx.lineWidth = 3; ctx.lineCap = 'round'; ctx.beginPath(); ctx.moveTo(this.x, this.y); ctx.lineTo(this.x - Math.cos(this.a)*this.len, this.y - Math.sin(this.a)*this.len); ctx.stroke(); } }
class Firefly extends Entity { constructor(w, h) { super(); this.x = Math.random() * w; this.y = h * 0.8 + Math.random() * h * 0.2; this.vx = (Math.random()-0.5)*20; this.vy = -10-Math.random()*20; this.r = 1.5+Math.random()*1.5; this.l = 5+Math.random()*5; this.ml = this.l; this.no = Math.random()*100; } update(dt) { this.l -= dt; if (this.l <= 0) this.alive = false; this.no += dt; this.vx += Math.sin(this.no*2)*1; this.vy += Math.cos(this.no*3)*0.5; this.x += this.vx*dt; this.y += this.vy*dt; } draw(ctx) { const a = Math.min(1, this.l / this.ml, (this.ml - this.l) * 2); ctx.save(); ctx.fillStyle = `rgba(200, 255, 50, ${a})`; ctx.shadowColor = `rgba(180, 255, 0, ${a})`; ctx.shadowBlur = 10; ctx.beginPath(); ctx.arc(this.x, this.y, this.r, 0, Math.PI * 2); ctx.fill(); ctx.fillStyle = `rgba(255, 255, 200, ${a})`; ctx.shadowBlur = 2; ctx.beginPath(); ctx.arc(this.x, this.y, this.r * 0.6, 0, Math.PI * 2); ctx.fill(); ctx.restore(); } }
class Bird extends Entity { constructor(x, y, speed, delay, isNight) { super(); this.x = x; this.y = y; this.speed = speed; this.delay = delay; this.wingOffset = 0; this.isNight = isNight; this.visible = false; } update(dt) { if (this.delay > 0) { this.delay -= dt; return; } this.visible = true; this.x += this.speed * dt; this.wingOffset += dt * 5; if (this.x < -300 || this.x > window.innerWidth + 300) this.alive = false; } draw(ctx) { if (!this.visible) return; ctx.save(); ctx.scale(0.6, 0.6); if (this.speed > 0) { ctx.translate(this.x/0.6, this.y/0.6); ctx.scale(-1, 1); ctx.translate(-this.x/0.6, -this.y/0.6); } ctx.strokeStyle = this.isNight ? '#000' : '#222'; ctx.lineWidth = 2; ctx.beginPath(); const wy = Math.sin(this.wingOffset) * 5; const dx = this.x/0.6; const dy = this.y/0.6; ctx.moveTo(dx, dy); ctx.quadraticCurveTo(dx + 10, dy - 10 + wy, dx + 20, dy); ctx.quadraticCurveTo(dx + 30, dy - 10 + wy, dx + 40, dy); ctx.stroke(); ctx.restore(); } }
class Moon { constructor(w, h) { this.reset(w, h); } reset(w, h) { this.r = 30 + Math.random() * 10; this.ph = Math.random(); this.pos = { x: -100, y: -100, vis: false }; } update(hF, w, h) { this.pos = getCelestialPosition(hF, w, h, 0.7, 12); } draw(ctx) { if (!this.pos.visible) return; ctx.save(); ctx.shadowColor = "#ffffff"; ctx.shadowBlur = 20; ctx.fillStyle = '#F4F6F0'; ctx.beginPath(); ctx.arc(this.pos.x, this.pos.y, this.r, 0, Math.PI * 2); ctx.fill(); ctx.shadowBlur = 0; ctx.fillStyle = 'rgba(20, 30, 40, 0.9)'; ctx.beginPath(); if (this.ph < 0.5) { ctx.arc(this.pos.x, this.pos.y, this.r, -Math.PI/2, Math.PI/2, true); const off = this.r * (1 - this.ph * 2); ctx.bezierCurveTo(this.pos.x + off, this.pos.y + this.r/2, this.pos.x + off, this.pos.y - this.r/2, this.pos.x, this.pos.y - this.r); } else { ctx.arc(this.pos.x, this.pos.y, this.r, -Math.PI/2, Math.PI/2, true); const off = this.r * ((this.ph - 0.5) * 2); ctx.bezierCurveTo(this.pos.x - off, this.pos.y + this.r/2, this.pos.x - off, this.pos.y - this.r/2, this.pos.x, this.pos.y - this.r); } ctx.fill(); ctx.restore(); } }
class Sun { constructor(w, h) { this.r = 40; this.pos = { x: -100, y: -100, vis: false }; } update(hF, w, h) { this.pos = getCelestialPosition(hF, w, h, 0.7, 0); } draw(ctx) { if (!this.pos.visible) return; ctx.save(); const g = ctx.createRadialGradient(this.pos.x, this.pos.y, this.r*0.5, this.pos.x, this.pos.y, this.r*2); g.addColorStop(0, 'rgba(255, 255, 200, 1)'); g.addColorStop(0.2, 'rgba(255, 200, 50, 0.8)'); g.addColorStop(1, 'rgba(255, 100, 0, 0)'); ctx.fillStyle = g; ctx.fillRect(this.pos.x - this.r*2, this.pos.y - this.r*2, this.r*4, this.r*4); ctx.fillStyle = '#FFD700'; ctx.shadowColor = 'orange'; ctx.shadowBlur = 50; ctx.beginPath(); ctx.arc(this.pos.x, this.pos.y, this.r, 0, Math.PI * 2); ctx.fill(); ctx.restore(); } }

state.sun = new Sun();

// --- ヘルパー関数 ---
function getCelestialPosition(hF, w, h, rR, tO = 0) {
    let aH = (hF + tO) % 24; let a = Math.PI * (1 - (aH - 6) / 12);
    if (aH < 6 || aH > 18) return { x: -100, y: h + 200, visible: false };
    return { x: w / 2 + Math.min(w, h) * rR * Math.cos(a), y: h * 0.8 - Math.min(w, h) * rR * Math.sin(a), visible: true };
}
function spawnBirdFlock(w, h, isN, countOverride = 0, pattern = 'auto') {
    const b = [];
    const count = countOverride > 0 ? countOverride : (Math.floor(Math.random() * 5) + 1);
    const isRight = Math.random() < 0.5;
    const direction = isRight ? 1 : -1;
    const sX = isRight ? -100 : w + 100;
    // 飛行機の半分以下の速度 (30〜60)
    const sp = (30 + Math.random() * 30) * direction;

    let isV = false;
    if (pattern === 'v_shape') isV = true;
    else if (pattern === 'scattered') isV = false;
    else { 
        if (count === 5) isV = true;
    }

    if (isV) {
        const ox = 40; // 横オフセットを拡大
        const oy = 25; // 縦オフセットを拡大
        // 高度調整: 画面の15%〜35% (頂上付近)
        const minY = h * 0.15; 
        const maxY = h * 0.35;
        const baseY = minY + Math.random() * (maxY - minY);

        // 5羽をV字配置
        // 先頭
        b.push(new Bird(sX, baseY, sp, 0, isN));
        // 2列目
        b.push(new Bird(sX - ox*direction, baseY - oy, sp, 0, isN));
        b.push(new Bird(sX - ox*direction, baseY + oy, sp, 0, isN));
        // 3列目
        b.push(new Bird(sX - ox*2*direction, baseY - oy*2, sp, 0, isN));
        b.push(new Bird(sX - ox*2*direction, baseY + oy*2, sp, 0, isN));
    } else { 
        for(let i=0; i<count; i++) {
            const delay = Math.random() * 0.9 + 0.1; 
            const minY = h * 0.15; const maxY = h * 0.40;
            const baseY = minY + Math.random() * (maxY - minY);
            const yOff = (Math.random() - 0.5) * 50; 
            b.push(new Bird(sX, baseY + yOff, sp, delay, isN));
        }
    }
    return b;
}
function checkRandomEvents() {
    const r = Math.random(); const hF = state.currentHourFloat; const isN = hF < 6 || hF >= 18; const w = state.width; const h = state.height;
    state.targetWindSpeed = 0.2 + Math.random() * 0.8;
    if (state.weather === 'clear' && r < (isN ? 0.1 : 0.3)) state.entities.push(new Cloud(w, h));
    if (isN) {
        if (Math.random() < 0.02 && !state.constellation) state.constellation = new Constellation(w, h);
        if (Math.random() < 0.03) state.entities.push(new ShootingStar(w, h));
        if (Math.random() < 0.02) state.entities.push(new NightAirplane(w, h));
        // オーロラは深夜(22-04)限定
        const isDeepNight = (hF < 4 || hF >= 22);
        if (isDeepNight && Math.random() < 0.005 && !state.aurora) state.aurora = new Aurora(w, h);
        // 流星群 (低確率)
        if (Math.random() < 0.005) state.entities.push(new MeteorShower(w, h));

        if (Math.random() < 0.1) { const c = 1 + Math.floor(Math.random() * 3); for(let i=0; i<c; i++) state.entities.push(new Firefly(w, h)); }
        // 夜のみのレア：動物(1~3匹)
        if (Math.random() < 0.01) {
            const c = 1 + Math.floor(Math.random() * 3);
            for(let i=0; i<c; i++) state.entities.push(new GroundAnimal(w, h));
        }
    } else {
        if (Math.random() < 0.1) { state.entities.push(...spawnBirdFlock(w, h, isN)); }
        if (Math.random() < 0.03) { if (Math.random() < 0.05) { state.entities.push(new CircleSkywriting(w, h)); } else { state.entities.push(new Airplane(w, h)); } }
        // 昼のみのレア：動物(1~3匹)
        if (Math.random() < 0.02) {
            const c = 1 + Math.floor(Math.random() * 3);
            for(let i=0; i<c; i++) state.entities.push(new GroundAnimal(w, h));
        }
    }
    if (state.weather !== 'clear' && Math.random() < 0.05) setWeather('clear');
}

// --- メインループ ---
function loop(timestamp) {
    if (!state.lastFrameTime) state.lastFrameTime = timestamp;
    const dt = (timestamp - state.lastFrameTime) / 1000;
    state.lastFrameTime = timestamp;
    const ctx = state.ctx; const w = state.width; const h = state.height;
    updateClock();
    const hF = state.currentHourFloat; const isN = hF < 6 || hF >= 18;
    state.windOffset += dt; state.currentWindSpeed += (state.targetWindSpeed - state.currentWindSpeed) * dt * 0.5;
    if (state.weather === 'rain' && Math.random() < 0.002) { 
        state.entities.push(new Lightning(w, h));
    }
    
    // 雪の積雪/雪解け処理
    if (state.weather === 'snow') {
        // 降雪中は積もる
        if (state.snowLevel < 1.0) state.snowLevel += dt * 0.02;
    } else {
        // 雪以外ならゆっくり溶ける (半日程度で消えるように)
        if (state.snowLevel > 0) state.snowLevel -= dt * 0.0002;
    }
    if (state.snowLevel < 0) state.snowLevel = 0;
    if (state.snowLevel > 1) state.snowLevel = 1;

    if(state.house) state.house.update(dt, isN);
    if(state.constellation) { state.constellation.update(dt); if(!state.constellation.alive) state.constellation = null; }
    if(state.rainbow) { state.rainbow.update(dt); if(!state.rainbow.alive) state.rainbow = null; }

    // 空 (グラデーション)
    const skyColors = getSkyColors(hF);
    if (state.weather === 'rain') {
        const skyGrad = ctx.createLinearGradient(0, 0, 0, h);
        skyGrad.addColorStop(0, '#2c3e50'); skyGrad.addColorStop(1, '#4ca1af');
        ctx.fillStyle = skyGrad;
    } else {
        const skyGrad = ctx.createLinearGradient(0, 0, 0, h);
        skyGrad.addColorStop(0, skyColors.top); skyGrad.addColorStop(1, skyColors.bottom);
        ctx.fillStyle = skyGrad;
    }
    ctx.fillRect(0, 0, w, h);

    if (isN) { 
        state.stars.forEach(star => { star.update(dt); star.draw(ctx, w, h, hF); }); 
        if (state.constellation) state.constellation.draw(ctx);
        if (state.aurora) { state.aurora.update(dt); state.aurora.draw(ctx); if (!state.aurora.alive) state.aurora = null; } 
    }
    state.sun.update(hF, w, h); state.sun.draw(ctx); if (state.moon) { state.moon.update(hF, w, h); state.moon.draw(ctx); }
    if(state.rainbow) state.rainbow.draw(ctx);

    const hCB = isN ? '#143b22' : '#8BC34A'; const hCM = isN ? '#0d2e1a' : '#689F38';
    ctx.fillStyle = hCB; ctx.beginPath(); ctx.moveTo(0, h * 0.6); ctx.bezierCurveTo(w * 0.3, h * 0.5, w * 0.7, h * 0.65, w, h * 0.55); ctx.lineTo(w, h); ctx.lineTo(0, h); ctx.fill();
    drawMountains(ctx, w, h, isN);
    ctx.fillStyle = hCM; ctx.beginPath(); ctx.moveTo(0, h * 0.75); ctx.bezierCurveTo(w * 0.4, h * 0.65, w * 0.6, h * 0.8, w, h * 0.7); ctx.lineTo(w, h); ctx.lineTo(0, h); ctx.fill();
    
    if(state.house) state.house.draw(ctx, isN);
    drawTree(ctx, w * 0.9, h * 0.55, 1.2, isN, 'round');
    if(state.house && state.house.residents.length > 0) state.house.residents.forEach(r => r.draw(ctx));

    drawForeground(ctx, w, h, isN, state.windOffset, state.currentWindSpeed);

    state.entities = state.entities.filter(e => e.alive); 
    state.entities.forEach(e => { e.update(dt); e.draw(ctx); });

    state.precipitations.forEach(p => { p.update(dt); p.draw(ctx); });
    state.precipitations = state.precipitations.filter(p => p.alive);
    if(state.weather !== 'clear' && state.precipitations.length < 100) {
        state.precipitations.push(new Precipitation(w, h, state.weather));
    }

    requestAnimationFrame(loop);
}

function drawMountains(ctx, w, h, isNight) {
    const mc1 = isNight ? '#0a2a1a' : '#5D4037'; const mc2 = isNight ? '#05180a' : '#3E2723';
    const baseY = h * 0.6;
    // 山1
    ctx.fillStyle = mc2; 
    ctx.beginPath(); ctx.moveTo(w * 0.1, baseY); ctx.bezierCurveTo(w * 0.3, h * 0.25, w * 0.5, h * 0.25, w * 0.7, baseY); ctx.lineTo(w * 0.1, baseY); ctx.fill();
    if(state.snowLevel > 0) {
        ctx.save(); ctx.clip();
        ctx.fillStyle = `rgba(255, 255, 255, ${state.snowLevel * 0.8})`;
        ctx.beginPath(); ctx.moveTo(w*0.1, baseY); ctx.bezierCurveTo(w*0.3, h*0.25, w*0.5, h*0.25, w*0.7, baseY);
        ctx.fillRect(0, 0, w, h * 0.6 * 0.8); ctx.restore();
    }
    // 山2
    ctx.fillStyle = mc1; 
    ctx.beginPath(); ctx.moveTo(w * 0.05, baseY); ctx.bezierCurveTo(w * 0.2, h * 0.4, w * 0.35, h * 0.4, w * 0.5, baseY); ctx.lineTo(w * 0.05, baseY); ctx.fill();
    if(state.snowLevel > 0) {
        ctx.save(); ctx.clip();
        ctx.fillStyle = `rgba(255, 255, 255, ${state.snowLevel * 0.8})`;
        ctx.fillRect(0, 0, w, h * 0.6 * 0.9); ctx.restore();
    }
}
function drawTree(ctx, x, y, scale, isN, type = 'round') {
    ctx.fillStyle = isN ? '#121212' : '#5D4037'; ctx.fillRect(x - (type==='round'?4:2)*scale, y, (type==='round'?8:4)*scale, (type==='round'?20:10)*scale);
    ctx.fillStyle = isN ? '#081f10' : '#2E7D32'; ctx.beginPath();
    if (type === 'round') {
        ctx.arc(x, y - 20 * scale, 22 * scale, 0, Math.PI * 2); ctx.arc(x, y - 32 * scale, 16 * scale, 0, Math.PI * 2);
        ctx.arc(x, y - 38 * scale, 14 * scale, 0, Math.PI * 2); ctx.arc(x, y - 25 * scale, 20 * scale, 0, Math.PI * 2);
        const offsets = [ [15, -15, 18], [10, -28, 18], [18, -20, 16], [8, -22, 15], [12, -24, 14], [5, -30, 13], [5, -12, 15], [14, -26, 13], [2, -18, 15], [4, -32, 12], [20, -18, 10], [10, -35, 10], [8, -10, 12], [1, -22, 10], [3, -35, 8] ];
        offsets.forEach(o => {
            ctx.moveTo(x + o[0]*scale, y + o[1]*scale); ctx.arc(x + o[0]*scale, y + o[1]*scale, o[2]*scale, 0, Math.PI * 2);
            ctx.moveTo(x - o[0]*scale, y + o[1]*scale); ctx.arc(x - o[0]*scale, y + o[1]*scale, o[2]*scale, 0, Math.PI * 2);
        });
    } else { ctx.arc(x, y - 5 * scale, 12 * scale, 0, Math.PI * 2); ctx.arc(x - 8 * scale, y - 2 * scale, 10 * scale, 0, Math.PI * 2); ctx.arc(x + 8 * scale, y - 2 * scale, 10 * scale, 0, Math.PI * 2); }
    ctx.fill();
}
function drawForeground(ctx, w, h, isN, wO, wS) {
    ctx.fillStyle = isN ? '#05180a' : '#1B5E20';
    for (let i = 0; i < w; i += 3) { const s = i * 132.1; const bH = 40 + Math.abs(Math.sin(s)) * 50; const wF = (Math.sin(wO * 0.8 + i * 0.005) + Math.sin(wO * 1.5 + i * 0.02) * 0.5) * wS; const l = Math.sin(s) * 5 + wF * 20; const bL = bH - Math.abs(l) * 0.4; ctx.beginPath(); ctx.moveTo(i, h); ctx.bezierCurveTo(i + l * 0.3, h - bL * 0.5, i + l * 0.7, h - bL * 0.8, i + l, h - bL); ctx.lineTo(i + l + 3, h - bL); ctx.bezierCurveTo(i + l * 0.7 + 2, h - bL * 0.8, i + l * 0.3 + 1, h - bL * 0.5, i + 4, h); ctx.fill(); }
}
function drawPlane(ctx, type) {
    if(type === 'day') {
        ctx.fillStyle = '#e0e0e0'; ctx.beginPath(); ctx.moveTo(20, 0); ctx.lineTo(0, -4); ctx.lineTo(5, 0); ctx.lineTo(-2, 4); ctx.lineTo(15, 3); ctx.fill();
        ctx.fillStyle = '#ccc'; for(let i=0; i<3; i++) { ctx.beginPath(); ctx.arc(5 + i*4, 0, 1.5, 0, Math.PI*2); ctx.fill(); }
    } else {
        ctx.fillStyle = '#0a0a0a'; ctx.beginPath(); ctx.moveTo(20, 0); ctx.lineTo(0, -4); ctx.lineTo(5, 0); ctx.lineTo(-2, 4); ctx.lineTo(15, 3); ctx.fill();
        ctx.save(); ctx.fillStyle = 'rgba(255, 240, 150, 0.9)'; ctx.shadowColor = 'rgba(255, 240, 100, 1)'; ctx.shadowBlur = 5;
        for(let i=0; i<3; i++) { ctx.beginPath(); ctx.arc(5 + i*4, 0, 1.5, 0, Math.PI*2); ctx.fill(); } ctx.restore();
    }
}
function getSkyColors(hour) {
    const keyframes = [
        [0, [15, 32, 39], [44, 83, 100]], [4, [20, 30, 48], [36, 59, 85]], [5, [44, 62, 80], [76, 161, 175]], [6, [255, 95, 109], [255, 195, 113]],
        [7, [86, 204, 242], [47, 128, 237]], [12, [79, 172, 254], [0, 242, 254]], [16, [86, 204, 242], [47, 128, 237]], [17, [242, 153, 74], [242, 201, 76]],
        [18, [255, 94, 98], [255, 153, 102]], [19, [20, 30, 48], [36, 59, 85]], [24, [15, 32, 39], [44, 83, 100]]
    ];
    let k1 = keyframes[0], k2 = keyframes[keyframes.length - 1];
    for (let i = 0; i < keyframes.length - 1; i++) { if (hour >= keyframes[i][0] && hour < keyframes[i+1][0]) { k1 = keyframes[i]; k2 = keyframes[i+1]; break; } }
    const t = (hour - k1[0]) / (k2[0] - k1[0]); const lerp = (a, b, t) => Math.round(a + (b - a) * t);
    const color = (c1, c2) => `rgb(${lerp(c1[0],c2[0],t)}, ${lerp(c1[1],c2[1],t)}, ${lerp(c1[2],c2[2],t)})`;
    return { top: color(k1[1], k2[1]), bottom: color(k1[2], k2[2]) };
}
function setupEventListeners() {
    const sM = document.getElementById('settings-modal'); const tS = document.getElementById('timezone-select');
    if (document.getElementById('settings-btn')) { document.getElementById('settings-btn').addEventListener('click', () => { if(state.isDPressed) { document.getElementById('normal-settings').classList.add('hidden'); document.getElementById('debug-menu').classList.remove('hidden'); } else { document.getElementById('normal-settings').classList.remove('hidden'); document.getElementById('debug-menu').classList.add('hidden'); } tS.value = state.timezone; sM.classList.remove('hidden'); }); }
    if (document.getElementById('close-settings')) { document.getElementById('close-settings').addEventListener('click', () => { state.timezone = tS.value; if(chrome.storage) chrome.storage.local.set({ timezone: state.timezone }); sM.classList.add('hidden'); updateClock(); }); }
    if (document.getElementById('fullscreen-btn')) { document.getElementById('fullscreen-btn').addEventListener('click', () => { !document.fullscreenElement ? document.documentElement.requestFullscreen().catch(e=>console.log(e)) : document.exitFullscreen(); }); }
    if (document.getElementById('close-debug')) { document.getElementById('close-debug').addEventListener('click', () => { sM.classList.add('hidden'); }); }
}
if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', init); else init();