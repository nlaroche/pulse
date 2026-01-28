import { useState, useEffect } from 'react';
import { addEventListener, removeEventListener, isInJuceWebView } from '../lib/juce-bridge';

export interface VisualizerData {
  rms: number;
  peak: number;
  delayPhase: number;
  feedbackLevel: number;
  mode: number;
  bypassed: boolean;
}

const defaultData: VisualizerData = {
  rms: 0,
  peak: 0,
  delayPhase: 0,
  feedbackLevel: 0,
  mode: 0,
  bypassed: false
};

export function useVisualizerData(): VisualizerData {
  const [data, setData] = useState<VisualizerData>(defaultData);

  useEffect(() => {
    if (!isInJuceWebView()) {
      const interval = setInterval(() => {
        setData({
          rms: 0.3 + Math.random() * 0.3,
          peak: 0.5 + Math.random() * 0.4,
          delayPhase: (Date.now() / 1000) % 1,
          feedbackLevel: 0.3 + Math.random() * 0.4,
          mode: 1,
          bypassed: false
        });
      }, 16);
      return () => clearInterval(interval);
    }

    const handleData = (event: any) => {
      setData({
        rms: event.rms ?? 0,
        peak: event.peak ?? 0,
        delayPhase: event.delayPhase ?? 0,
        feedbackLevel: event.feedbackLevel ?? 0,
        mode: event.mode ?? 0,
        bypassed: event.bypassed ?? false
      });
    };

    addEventListener('visualizerData', handleData);
    return () => removeEventListener('visualizerData', handleData);
  }, []);

  return data;
}
