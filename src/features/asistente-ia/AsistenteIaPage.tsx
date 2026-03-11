import { useState } from 'react';
import { executeAi } from '@/services/aiService';
import { useAppStore } from '@/store/useAppStore';

export function AsistenteIaPage() {
  const [provider, setProvider] = useState<'ChatGPT'|'Claude'|'Gemini'|'Local LLM'>('ChatGPT');
  const [prompt, setPrompt] = useState('');
  const [result, setResult] = useState('');
  const refresh = useAppStore((s) => s.refresh);
  const history = useAppStore((s) => s.aiHistory);

  const run = async (action: 'redactar' | 'resumir' | 'corregir' | 'tareas') => {
    setResult(await executeAi(provider, prompt, action));
    refresh();
  };

  return <section className="grid gap-3 lg:grid-cols-2">
    <div className="card space-y-2"><select className="input" value={provider} onChange={(e)=>setProvider(e.target.value as any)}><option>ChatGPT</option><option>Claude</option><option>Gemini</option><option>Local LLM</option></select><textarea className="input min-h-40" value={prompt} onChange={(e)=>setPrompt(e.target.value)} placeholder="Prompt jurídico..."/><div className="flex gap-2 text-xs"><button onClick={()=>run('redactar')}>Redactar</button><button onClick={()=>run('resumir')}>Resumir</button><button onClick={()=>run('corregir')}>Corregir estilo</button><button onClick={()=>run('tareas')}>Extraer tareas</button></div><pre className="whitespace-pre-wrap text-sm">{result}</pre></div>
    <div className="card"><h3 className="mb-2 font-semibold">Historial local</h3><ul className="space-y-2 text-xs">{history.map((h)=><li key={h.id}><strong>{h.provider}</strong> · {h.prompt.slice(0,60)}</li>)}</ul></div>
  </section>;
}
