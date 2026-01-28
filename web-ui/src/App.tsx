import React, { useState, useCallback } from 'react';
import { PulseVisualizer } from './components/PulseVisualizer';
import { useSliderParam, useToggleParam, useChoiceParam } from './hooks/useJuceParam';

// Inline Knob component
function Knob({ value, min = 0, max = 100, label, unit = '%', color = '#3b82f6', size = 'md', bipolar = false, onChange, onDragStart, onDragEnd }: any) {
  const [isHovered, setIsHovered] = React.useState(false);
  const isDragging = React.useRef(false);
  const startY = React.useRef(0);
  const startValue = React.useRef(0);

  const sizes: any = { sm: { outer: 52, inner: 40, stroke: 3 }, md: { outer: 68, inner: 54, stroke: 4 }, lg: { outer: 88, inner: 72, stroke: 5 } };
  const s = sizes[size];
  const radius = (s.inner - s.stroke) / 2;
  const circumference = 2 * Math.PI * radius;
  const arcLength = 0.75;
  const normalizedValue = (value - min) / (max - min);
  const rotation = -135 + normalizedValue * 270;

  React.useEffect(() => {
    const handleMouseMove = (e: MouseEvent) => {
      if (!isDragging.current) return;
      const deltaY = startY.current - e.clientY;
      const sensitivity = e.shiftKey ? 0.1 : 0.5;
      const range = max - min;
      const delta = (deltaY * sensitivity * range) / 150;
      onChange(Math.max(min, Math.min(max, startValue.current + delta)));
    };
    const handleMouseUp = () => { if (isDragging.current) { isDragging.current = false; onDragEnd?.(); document.body.style.cursor = ''; } };
    document.addEventListener('mousemove', handleMouseMove);
    document.addEventListener('mouseup', handleMouseUp);
    return () => { document.removeEventListener('mousemove', handleMouseMove); document.removeEventListener('mouseup', handleMouseUp); };
  }, [min, max, onChange, onDragEnd]);

  return (
    <div style={{ width: s.outer, textAlign: 'center' }} onMouseEnter={() => setIsHovered(true)} onMouseLeave={() => setIsHovered(false)}>
      <div onMouseDown={(e) => { isDragging.current = true; startY.current = e.clientY; startValue.current = value; onDragStart?.(); document.body.style.cursor = 'grabbing'; }} onDoubleClick={() => onChange(bipolar ? (min + max) / 2 : min)} style={{ width: s.outer, height: s.outer, position: 'relative', cursor: 'grab' }}>
        <svg width={s.outer} height={s.outer} style={{ position: 'absolute', top: 0, left: 0 }}>
          <circle cx={s.outer / 2} cy={s.outer / 2} r={radius} fill="none" stroke="rgba(255,255,255,0.08)" strokeWidth={s.stroke} strokeDasharray={`${circumference * arcLength} ${circumference}`} strokeLinecap="round" transform={`rotate(135, ${s.outer / 2}, ${s.outer / 2})`} />
          <circle cx={s.outer / 2} cy={s.outer / 2} r={radius} fill="none" stroke={color} strokeWidth={s.stroke} strokeDasharray={`${circumference * normalizedValue * arcLength} ${circumference}`} strokeLinecap="round" transform={`rotate(135, ${s.outer / 2}, ${s.outer / 2})`} style={{ filter: `drop-shadow(0 0 ${isHovered ? 8 : 4}px ${color})` }} />
        </svg>
        <div style={{ position: 'absolute', top: (s.outer - s.inner + 8) / 2, left: (s.outer - s.inner + 8) / 2, width: s.inner - 8, height: s.inner - 8, borderRadius: '50%', background: 'radial-gradient(circle at 30% 30%, #2a2a2e, #18181c)', boxShadow: 'inset 0 2px 4px rgba(255,255,255,0.05), 0 4px 12px rgba(0,0,0,0.5)', transform: `rotate(${rotation}deg)` }}>
          <div style={{ position: 'absolute', top: 6, left: '50%', transform: 'translateX(-50%)', width: 4, height: 4, borderRadius: '50%', background: color, boxShadow: `0 0 6px ${color}` }} />
        </div>
      </div>
      <div style={{ marginTop: 6, fontSize: 9, fontWeight: 600, letterSpacing: '1.5px', color: 'rgba(255,255,255,0.5)', textTransform: 'uppercase' as const }}>{label}</div>
      <div style={{ fontSize: 11, fontWeight: 500, color: isHovered ? color : 'rgba(255,255,255,0.7)' }}>{Math.round(value)}{unit}</div>
    </div>
  );
}

// Inline Toggle
function Toggle({ value, label, color = '#3b82f6', onChange }: any) {
  return (
    <button onClick={() => onChange(!value)} style={{ display: 'flex', alignItems: 'center', gap: 8, padding: '8px 12px', background: value ? color + '20' : 'rgba(0,0,0,0.3)', border: `1px solid ${value ? color : 'rgba(255,255,255,0.1)'}`, borderRadius: 6, cursor: 'pointer', transition: 'all 0.2s' }}>
      <div style={{ width: 32, height: 18, background: value ? color : 'rgba(255,255,255,0.1)', borderRadius: 9, position: 'relative', transition: 'all 0.2s' }}>
        <div style={{ position: 'absolute', top: 2, left: value ? 16 : 2, width: 14, height: 14, background: '#fff', borderRadius: '50%', transition: 'left 0.2s', boxShadow: '0 2px 4px rgba(0,0,0,0.3)' }} />
      </div>
      <span style={{ fontSize: 10, fontWeight: 600, letterSpacing: 1, color: value ? color : 'rgba(255,255,255,0.5)', textTransform: 'uppercase' as const }}>{label}</span>
    </button>
  );
}

// Mode Selector
const modes = [
  { name: 'DIGITAL', color: '#3b82f6' },
  { name: 'TAPE', color: '#f59e0b' },
  { name: 'ANALOG', color: '#10b981' },
  { name: 'GLITCH', color: '#ef4444' }
];

function PluginUI() {
  const delayTime = useSliderParam('delayTime', 375);
  const feedback = useSliderParam('feedback', 40);
  const pingPong = useToggleParam('pingPong', false);
  const modRate = useSliderParam('modRate', 30);
  const modDepth = useSliderParam('modDepth', 15);
  const drift = useSliderParam('drift', 10);
  const lowCut = useSliderParam('lowCut', 20);
  const highCut = useSliderParam('highCut', 70);
  const diffusion = useSliderParam('diffusion', 0);
  const saturation = useSliderParam('saturation', 20);
  const mode = useChoiceParam('mode', 4, 1);
  const mix = useSliderParam('mix', 35);
  const width = useSliderParam('width', 100);
  const ducking = useSliderParam('ducking', 0);
  const bypass = useToggleParam('bypass', false);

  const currentColor = modes[mode.value]?.color || modes[0].color;

  return (
    <div className="plugin-container" style={{ '--accent': currentColor } as React.CSSProperties}>
      <header className="header">
        <h1 className={`title ${bypass.value ? 'bypassed' : ''}`} onClick={bypass.toggle}>PULSE</h1>
      </header>

      <main className="main">
        <section className="panel">
          <h2 className="panel-title">Delay</h2>
          <div className="knob-grid">
            <Knob value={delayTime.value} min={1} max={2000} label="TIME" unit="ms" color={currentColor} size="lg" onChange={delayTime.setValue} onDragStart={delayTime.dragStart} onDragEnd={delayTime.dragEnd} />
            <Knob value={feedback.value} label="FEEDBACK" color={currentColor} onChange={feedback.setValue} onDragStart={feedback.dragStart} onDragEnd={feedback.dragEnd} />
          </div>
          <Toggle value={pingPong.value} label="Ping Pong" color={currentColor} onChange={pingPong.setValue} />
        </section>

        <section className="visualizer-section">
          <PulseVisualizer mode={mode.value} delayTime={delayTime.value} feedback={feedback.value / 100} />
          <div className="mode-buttons">
            {modes.map((m, i) => (
              <button key={m.name} className={`mode-btn ${mode.value === i ? 'active' : ''}`} onClick={() => mode.setChoice(i)} style={{ '--mode-color': m.color } as React.CSSProperties}>
                {m.name}
              </button>
            ))}
          </div>
        </section>

        <section className="panel">
          <h2 className="panel-title">Modulation</h2>
          <div className="knob-grid">
            <Knob value={modRate.value} label="RATE" color={currentColor} onChange={modRate.setValue} onDragStart={modRate.dragStart} onDragEnd={modRate.dragEnd} />
            <Knob value={modDepth.value} label="DEPTH" color={currentColor} onChange={modDepth.setValue} onDragStart={modDepth.dragStart} onDragEnd={modDepth.dragEnd} />
            <Knob value={drift.value} label="DRIFT" color={currentColor} onChange={drift.setValue} onDragStart={drift.dragStart} onDragEnd={drift.dragEnd} />
          </div>
        </section>
      </main>

      <footer className="footer">
        <div className="footer-group">
          <span className="footer-label">Tone</span>
          <div className="footer-knobs">
            <Knob value={lowCut.value} label="LOW CUT" color={currentColor} size="sm" onChange={lowCut.setValue} onDragStart={lowCut.dragStart} onDragEnd={lowCut.dragEnd} />
            <Knob value={highCut.value} label="HIGH CUT" color={currentColor} size="sm" onChange={highCut.setValue} onDragStart={highCut.dragStart} onDragEnd={highCut.dragEnd} />
            <Knob value={diffusion.value} label="DIFFUSE" color={currentColor} size="sm" onChange={diffusion.setValue} onDragStart={diffusion.dragStart} onDragEnd={diffusion.dragEnd} />
            <Knob value={saturation.value} label="SATURATE" color={currentColor} size="sm" onChange={saturation.setValue} onDragStart={saturation.dragStart} onDragEnd={saturation.dragEnd} />
          </div>
        </div>
        <div className="footer-divider" />
        <div className="footer-group">
          <span className="footer-label">Output</span>
          <div className="footer-knobs">
            <Knob value={mix.value} label="MIX" color={currentColor} onChange={mix.setValue} onDragStart={mix.dragStart} onDragEnd={mix.dragEnd} />
            <Knob value={width.value} min={0} max={200} label="WIDTH" color={currentColor} onChange={width.setValue} onDragStart={width.dragStart} onDragEnd={width.dragEnd} />
            <Knob value={ducking.value} label="DUCK" color={currentColor} size="sm" onChange={ducking.setValue} onDragStart={ducking.dragStart} onDragEnd={ducking.dragEnd} />
          </div>
        </div>
      </footer>
    </div>
  );
}

export default function App() {
  const [activated, setActivated] = useState(true);  // Skip activation for now
  if (!activated) return null;
  return <PluginUI />;
}
