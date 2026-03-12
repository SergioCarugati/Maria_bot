import { useState, useEffect } from 'react';
import { Wifi, WifiOff, Signal, Globe } from 'lucide-react';

export default function Conectividad() {
  const [online, setOnline] = useState(navigator.onLine);
  const [connectionType, setConnectionType] = useState<string>('Desconocido');

  useEffect(() => {
    const onOnline = () => setOnline(true);
    const onOffline = () => setOnline(false);
    window.addEventListener('online', onOnline);
    window.addEventListener('offline', onOffline);

    // Try to get connection info
    const nav = navigator as any;
    if (nav.connection) {
      setConnectionType(nav.connection.effectiveType || nav.connection.type || 'Desconocido');
      const onChange = () => {
        setConnectionType(nav.connection.effectiveType || nav.connection.type || 'Desconocido');
      };
      nav.connection.addEventListener('change', onChange);
      return () => {
        window.removeEventListener('online', onOnline);
        window.removeEventListener('offline', onOffline);
        nav.connection.removeEventListener('change', onChange);
      };
    }

    return () => {
      window.removeEventListener('online', onOnline);
      window.removeEventListener('offline', onOffline);
    };
  }, []);

  return (
    <div className="space-y-6">
      <h1 className="text-2xl font-bold flex items-center gap-2">
        {online ? (
          <Wifi className="w-6 h-6 text-green-500" />
        ) : (
          <WifiOff className="w-6 h-6 text-red-500" />
        )}
        Conectividad
      </h1>

      <div className="max-w-lg">
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-6 space-y-6">
          <div className="flex items-center gap-4">
            <div
              className={`w-16 h-16 rounded-full flex items-center justify-center ${
                online ? 'bg-green-100 dark:bg-green-900/30' : 'bg-red-100 dark:bg-red-900/30'
              }`}
            >
              {online ? (
                <Wifi className="w-8 h-8 text-green-500" />
              ) : (
                <WifiOff className="w-8 h-8 text-red-500" />
              )}
            </div>
            <div>
              <h2 className="text-xl font-bold">
                {online ? 'En linea' : 'Sin conexion'}
              </h2>
              <p className="text-sm text-slate-500">
                {online
                  ? 'Tu conexion a internet esta activa.'
                  : 'No se detecta conexion a internet.'}
              </p>
            </div>
          </div>

          <div className="space-y-3">
            <div className="flex items-center gap-3 p-3 bg-slate-50 dark:bg-slate-900 rounded-lg">
              <Signal className="w-5 h-5 text-slate-400" />
              <div>
                <div className="text-xs text-slate-500">Estado</div>
                <div className="text-sm font-medium">
                  {online ? 'Conectado' : 'Desconectado'}
                </div>
              </div>
            </div>
            <div className="flex items-center gap-3 p-3 bg-slate-50 dark:bg-slate-900 rounded-lg">
              <Globe className="w-5 h-5 text-slate-400" />
              <div>
                <div className="text-xs text-slate-500">Tipo de conexion</div>
                <div className="text-sm font-medium">{connectionType}</div>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
