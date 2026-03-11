import { useState } from 'react';

export function CalculadoraPage() {
  const [value, setValue] = useState('');
  return <section className="card max-w-md"><input className="input" value={value} onChange={(e)=>setValue(e.target.value)} placeholder="2+2*5" /><p className="mt-3 text-sm">Resultado: {(() => { try { return Function(`return (${value || 0})`)(); } catch { return 'expresión inválida'; } })()}</p></section>;
}
