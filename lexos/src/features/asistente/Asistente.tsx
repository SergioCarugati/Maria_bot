import { useState } from 'react';
import { Bot, Send, Loader2, History } from 'lucide-react';
import { consultarIA } from '../../services/aiService';
import { consultasRepo } from '../../repositories';
import type { ConsultaIA } from '../../types/models';

type Proveedor = 'ChatGPT' | 'Claude' | 'Gemini' | 'Local LLM';
type Accion = 'redactar' | 'resumir' | 'corregir_estilo' | 'extraer_tareas';

const acciones: { value: Accion; label: string }[] = [
  { value: 'redactar', label: 'Redactar escrito' },
  { value: 'resumir', label: 'Resumir texto' },
  { value: 'corregir_estilo', label: 'Corregir estilo' },
  { value: 'extraer_tareas', label: 'Extraer tareas' },
];

const proveedores: Proveedor[] = ['ChatGPT', 'Claude', 'Gemini', 'Local LLM'];

export default function Asistente() {
  const [proveedor, setProveedor] = useState<Proveedor>('Claude');
  const [accion, setAccion] = useState<Accion>('redactar');
  const [entrada, setEntrada] = useState('');
  const [respuesta, setRespuesta] = useState('');
  const [loading, setLoading] = useState(false);
  const [historial, setHistorial] = useState<ConsultaIA[]>(() => consultasRepo.getAll());
  const [showHistory, setShowHistory] = useState(false);

  const enviar = async () => {
    if (!entrada.trim() || loading) return;
    setLoading(true);
    setRespuesta('');
    try {
      const resp = await consultarIA(proveedor, accion, entrada);
      setRespuesta(resp);
      const consulta: ConsultaIA = {
        id: `c_${Date.now()}`,
        proveedor,
        accion,
        entrada: entrada.trim(),
        respuesta: resp,
        fecha: new Date().toISOString(),
      };
      consultasRepo.create(consulta);
      setHistorial(consultasRepo.getAll());
    } catch {
      setRespuesta('Error al procesar la consulta.');
    } finally {
      setLoading(false);
    }
  };

  const loadFromHistory = (c: ConsultaIA) => {
    setProveedor(c.proveedor);
    setAccion(c.accion);
    setEntrada(c.entrada);
    setRespuesta(c.respuesta);
    setShowHistory(false);
  };

  return (
    <div className="space-y-6">
      <div className="flex items-center justify-between">
        <h1 className="text-2xl font-bold flex items-center gap-2">
          <Bot className="w-6 h-6 text-cyan-500" />
          Asistente IA
        </h1>
        <button
          onClick={() => setShowHistory(!showHistory)}
          className="flex items-center gap-2 px-4 py-2 bg-slate-200 dark:bg-slate-700 rounded-lg text-sm hover:bg-slate-300 dark:hover:bg-slate-600"
        >
          <History className="w-4 h-4" />
          Historial ({historial.length})
        </button>
      </div>

      <p className="text-sm text-amber-600 bg-amber-50 dark:bg-amber-900/20 p-3 rounded-lg border border-amber-200 dark:border-amber-800">
        Modo mock: las respuestas son simuladas. Conecta tu API key para respuestas reales.
      </p>

      {showHistory && (
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5 space-y-3 max-h-64 overflow-y-auto">
          <h3 className="font-semibold text-sm">Historial de consultas</h3>
          {historial.length === 0 ? (
            <p className="text-xs text-slate-500">Sin consultas previas.</p>
          ) : (
            [...historial].reverse().map((c) => (
              <button
                key={c.id}
                onClick={() => loadFromHistory(c)}
                className="w-full text-left p-2 rounded-lg hover:bg-slate-50 dark:hover:bg-slate-700 text-sm border border-slate-100 dark:border-slate-700"
              >
                <div className="flex justify-between text-xs text-slate-500">
                  <span>
                    {c.proveedor} - {c.accion}
                  </span>
                  <span>{new Date(c.fecha).toLocaleDateString('es-AR')}</span>
                </div>
                <div className="truncate mt-1">{c.entrada}</div>
              </button>
            ))
          )}
        </div>
      )}

      <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
        {/* Input */}
        <div className="space-y-4">
          <div className="flex gap-3">
            <div className="flex-1">
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Proveedor
              </label>
              <select
                value={proveedor}
                onChange={(e) => setProveedor(e.target.value as Proveedor)}
                className="input-field"
              >
                {proveedores.map((p) => (
                  <option key={p} value={p}>
                    {p}
                  </option>
                ))}
              </select>
            </div>
            <div className="flex-1">
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Accion
              </label>
              <select
                value={accion}
                onChange={(e) => setAccion(e.target.value as Accion)}
                className="input-field"
              >
                {acciones.map((a) => (
                  <option key={a.value} value={a.value}>
                    {a.label}
                  </option>
                ))}
              </select>
            </div>
          </div>
          <textarea
            value={entrada}
            onChange={(e) => setEntrada(e.target.value)}
            placeholder="Escribe tu consulta o pega el texto aqui..."
            rows={8}
            className="w-full p-3 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-white dark:bg-slate-800 resize-none focus:outline-none focus:ring-2 focus:ring-cyan-400"
          />
          <button
            onClick={enviar}
            disabled={loading || !entrada.trim()}
            className="flex items-center gap-2 px-6 py-2 bg-cyan-600 text-white rounded-lg text-sm hover:bg-cyan-700 disabled:opacity-50 disabled:cursor-not-allowed transition-colors"
          >
            {loading ? (
              <Loader2 className="w-4 h-4 animate-spin" />
            ) : (
              <Send className="w-4 h-4" />
            )}
            {loading ? 'Procesando...' : 'Enviar'}
          </button>
        </div>

        {/* Output */}
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5">
          <h3 className="font-semibold text-sm mb-3">Respuesta</h3>
          {respuesta ? (
            <pre className="text-sm whitespace-pre-wrap text-slate-700 dark:text-slate-300 font-sans">
              {respuesta}
            </pre>
          ) : (
            <p className="text-sm text-slate-400">
              La respuesta aparecera aqui...
            </p>
          )}
        </div>
      </div>
    </div>
  );
}
