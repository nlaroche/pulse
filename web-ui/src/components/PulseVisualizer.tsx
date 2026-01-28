import React, { useRef, useEffect } from 'react';
import { useVisualizerData } from '../hooks/useVisualizerData';

interface PulseVisualizerProps {
  mode: number;
  delayTime: number;
  feedback: number;
}

const modeColors = [
  { primary: '#3b82f6', secondary: '#60a5fa' },  // Digital - blue
  { primary: '#f59e0b', secondary: '#fbbf24' },  // Tape - amber
  { primary: '#10b981', secondary: '#34d399' },  // Analog - emerald
  { primary: '#ef4444', secondary: '#f87171' }   // Glitch - red
];

export function PulseVisualizer({ mode, delayTime, feedback }: PulseVisualizerProps) {
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const visualizerData = useVisualizerData();
  const animationRef = useRef<number>();
  const timeRef = useRef(0);
  const historyRef = useRef<number[]>(new Array(120).fill(0));

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;

    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    const width = canvas.width;
    const height = canvas.height;
    const colors = modeColors[mode] || modeColors[0];

    const animate = () => {
      timeRef.current += 0.016;
      const t = timeRef.current;

      // Clear
      ctx.fillStyle = '#08080a';
      ctx.fillRect(0, 0, width, height);

      const { rms, peak, delayPhase, feedbackLevel } = visualizerData;

      // Update history
      historyRef.current.shift();
      historyRef.current.push(feedbackLevel);

      // Draw delay line visualization
      ctx.save();
      ctx.translate(width / 2, height / 2);

      // Background rings
      for (let i = 0; i < 4; i++) {
        const radius = 40 + i * 35;
        ctx.beginPath();
        ctx.arc(0, 0, radius, 0, Math.PI * 2);
        ctx.strokeStyle = `rgba(255,255,255,0.03)`;
        ctx.lineWidth = 1;
        ctx.stroke();
      }

      // Delay time indicator ring
      const delayRadius = 40 + (delayTime / 2000) * 100;
      ctx.beginPath();
      ctx.arc(0, 0, delayRadius, 0, Math.PI * 2);
      ctx.strokeStyle = colors.primary + '40';
      ctx.lineWidth = 3;
      ctx.stroke();

      // Feedback spiral
      const numPoints = 64;
      const spiralTurns = 2 + feedback * 3;

      ctx.beginPath();
      for (let i = 0; i < numPoints; i++) {
        const progress = i / numPoints;
        const angle = progress * spiralTurns * Math.PI * 2 + t * 2;
        const radius = 30 + progress * 90;
        const amplitude = (1 - progress) * feedbackLevel * 30;

        const wobble = mode === 1 ? Math.sin(t * 3 + i * 0.5) * 3 : 0;  // Tape wobble
        const glitch = mode === 3 && Math.random() > 0.98 ? (Math.random() - 0.5) * 20 : 0;

        const x = Math.cos(angle) * (radius + amplitude + wobble + glitch);
        const y = Math.sin(angle) * (radius + amplitude + wobble + glitch);

        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }

      const gradient = ctx.createLinearGradient(-100, 0, 100, 0);
      gradient.addColorStop(0, colors.primary + '00');
      gradient.addColorStop(0.3, colors.primary);
      gradient.addColorStop(0.7, colors.secondary);
      gradient.addColorStop(1, colors.secondary + '00');

      ctx.strokeStyle = gradient;
      ctx.lineWidth = 2;
      ctx.stroke();

      // Center pulse
      const pulseSize = 20 + rms * 30 + Math.sin(delayPhase * Math.PI * 2) * 5;

      ctx.beginPath();
      ctx.arc(0, 0, pulseSize, 0, Math.PI * 2);
      const pulseGradient = ctx.createRadialGradient(0, 0, 0, 0, 0, pulseSize);
      pulseGradient.addColorStop(0, colors.primary);
      pulseGradient.addColorStop(0.5, colors.primary + '80');
      pulseGradient.addColorStop(1, colors.primary + '00');
      ctx.fillStyle = pulseGradient;
      ctx.fill();

      // Echo dots representing repeats
      const numEchoes = Math.floor(feedback * 6) + 1;
      for (let i = 0; i < numEchoes; i++) {
        const echoProgress = (i + 1) / (numEchoes + 1);
        const echoAngle = t * 1.5 + echoProgress * Math.PI * 2;
        const echoRadius = 50 + echoProgress * 70;
        const echoSize = (1 - echoProgress) * 8 + peak * 5;
        const echoOpacity = (1 - echoProgress) * 0.8;

        const ex = Math.cos(echoAngle) * echoRadius;
        const ey = Math.sin(echoAngle) * echoRadius;

        ctx.beginPath();
        ctx.arc(ex, ey, echoSize, 0, Math.PI * 2);
        ctx.fillStyle = colors.secondary + Math.floor(echoOpacity * 255).toString(16).padStart(2, '0');
        ctx.fill();
      }

      ctx.restore();

      // Waveform at bottom
      const waveHeight = 40;
      const waveY = height - 50;

      ctx.beginPath();
      ctx.moveTo(0, waveY);

      for (let i = 0; i < historyRef.current.length; i++) {
        const x = (i / historyRef.current.length) * width;
        const y = waveY - historyRef.current[i] * waveHeight;
        ctx.lineTo(x, y);
      }

      ctx.lineTo(width, waveY);
      ctx.strokeStyle = colors.primary + '60';
      ctx.lineWidth = 1.5;
      ctx.stroke();

      // Fill under waveform
      ctx.lineTo(width, waveY);
      ctx.lineTo(0, waveY);
      ctx.closePath();
      const waveGradient = ctx.createLinearGradient(0, waveY - waveHeight, 0, waveY);
      waveGradient.addColorStop(0, colors.primary + '30');
      waveGradient.addColorStop(1, colors.primary + '00');
      ctx.fillStyle = waveGradient;
      ctx.fill();

      // Vignette
      const vignette = ctx.createRadialGradient(
        width / 2, height / 2, width * 0.3,
        width / 2, height / 2, width * 0.7
      );
      vignette.addColorStop(0, 'transparent');
      vignette.addColorStop(1, 'rgba(0,0,0,0.4)');
      ctx.fillStyle = vignette;
      ctx.fillRect(0, 0, width, height);

      animationRef.current = requestAnimationFrame(animate);
    };

    animate();

    return () => {
      if (animationRef.current) cancelAnimationFrame(animationRef.current);
    };
  }, [mode, delayTime, feedback, visualizerData]);

  return (
    <div className="pulse-visualizer">
      <canvas
        ref={canvasRef}
        width={280}
        height={280}
        style={{ width: '100%', height: '100%', borderRadius: 12 }}
      />
      <style>{`
        .pulse-visualizer {
          width: 280px;
          height: 280px;
          background: #0a0a0c;
          border-radius: 16px;
          border: 1px solid rgba(255,255,255,0.06);
          box-shadow: inset 0 2px 10px rgba(0,0,0,0.5), 0 8px 32px rgba(0,0,0,0.3);
          overflow: hidden;
        }
      `}</style>
    </div>
  );
}
