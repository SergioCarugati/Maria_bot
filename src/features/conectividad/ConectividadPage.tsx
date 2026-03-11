import { useEffect, useState } from 'react';

export function ConectividadPage() {
  const [online, setOnline] = useState(navigator.onLine);
  useEffect(() => {
    const on = () => setOnline(true); const off = () => setOnline(false);
    window.addEventListener('online', on); window.addEventListener('offline', off);
    return () => { window.removeEventListener('online', on); window.removeEventListener('offline', off); };
  }, []);

  const connection = (navigator as any).connection?.effectiveType ?? 'no disponible';

  return <section className="card space-y-2 text-sm"><p>Estado: <strong>{online ? 'Online' : 'Offline'}</strong></p><p>Tipo de conexión: {connection}</p><button className="rounded bg-slate-100 px-2 py-1" onClick={async () => {
    if (!('bluetooth' in navigator)) return alert('Bluetooth no soportado en este entorno.');
    alert('Bluetooth disponible para pruebas básicas.');
  }}>Probar Bluetooth</button><p className="text-xs text-slate-500">LexOS no intenta controlar Wi-Fi del sistema desde web; muestra solo capacidades reales.</p></section>;
}
