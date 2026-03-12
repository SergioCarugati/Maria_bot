import { useState } from 'react';
import { Globe, Star, ExternalLink, Plus, Trash2 } from 'lucide-react';
import { portalesRepo } from '../../repositories';
import type { Portal } from '../../types/models';

export default function Portales() {
  const [portales, setPortales] = useState<Portal[]>(() => portalesRepo.getAll());
  const [showForm, setShowForm] = useState(false);
  const [nombre, setNombre] = useState('');
  const [url, setUrl] = useState('');
  const [descripcion, setDescripcion] = useState('');

  const refresh = () => setPortales(portalesRepo.getAll());

  const toggleFavorito = (id: string) => {
    const p = portales.find((x) => x.id === id);
    if (p) {
      portalesRepo.update(id, { favorito: !p.favorito });
      refresh();
    }
  };

  const addPortal = () => {
    if (!nombre.trim() || !url.trim()) return;
    const nuevo: Portal = {
      id: `p_${Date.now()}`,
      nombre: nombre.trim(),
      url: url.trim().startsWith('http') ? url.trim() : `https://${url.trim()}`,
      descripcion: descripcion.trim(),
      favorito: false,
      personalizado: true,
    };
    portalesRepo.create(nuevo);
    setNombre('');
    setUrl('');
    setDescripcion('');
    setShowForm(false);
    refresh();
  };

  const removePortal = (id: string) => {
    portalesRepo.remove(id);
    refresh();
  };

  const favoritos = portales.filter((p) => p.favorito);
  const otros = portales.filter((p) => !p.favorito);

  return (
    <div className="space-y-6">
      <div className="flex items-center justify-between">
        <h1 className="text-2xl font-bold flex items-center gap-2">
          <Globe className="w-6 h-6 text-blue-500" />
          Portales Juridicos
        </h1>
        <button
          onClick={() => setShowForm(!showForm)}
          className="flex items-center gap-2 px-4 py-2 bg-blue-600 text-white rounded-lg text-sm hover:bg-blue-700 transition-colors"
        >
          <Plus className="w-4 h-4" />
          Agregar portal
        </button>
      </div>

      {showForm && (
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5 space-y-3">
          <h3 className="font-semibold">Nuevo portal personalizado</h3>
          <input
            value={nombre}
            onChange={(e) => setNombre(e.target.value)}
            placeholder="Nombre del portal"
            className="w-full p-2 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-slate-50 dark:bg-slate-700 focus:outline-none focus:ring-2 focus:ring-blue-400"
          />
          <input
            value={url}
            onChange={(e) => setUrl(e.target.value)}
            placeholder="URL (ej: https://ejemplo.com)"
            className="w-full p-2 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-slate-50 dark:bg-slate-700 focus:outline-none focus:ring-2 focus:ring-blue-400"
          />
          <input
            value={descripcion}
            onChange={(e) => setDescripcion(e.target.value)}
            placeholder="Descripcion (opcional)"
            className="w-full p-2 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-slate-50 dark:bg-slate-700 focus:outline-none focus:ring-2 focus:ring-blue-400"
          />
          <div className="flex gap-2">
            <button
              onClick={addPortal}
              className="px-4 py-2 bg-blue-600 text-white rounded-lg text-sm hover:bg-blue-700"
            >
              Guardar
            </button>
            <button
              onClick={() => setShowForm(false)}
              className="px-4 py-2 bg-slate-200 dark:bg-slate-600 rounded-lg text-sm hover:bg-slate-300"
            >
              Cancelar
            </button>
          </div>
        </div>
      )}

      {favoritos.length > 0 && (
        <>
          <h2 className="text-lg font-semibold text-amber-600">Favoritos</h2>
          <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-4">
            {favoritos.map((p) => (
              <PortalCard
                key={p.id}
                portal={p}
                onToggleFav={toggleFavorito}
                onRemove={removePortal}
              />
            ))}
          </div>
        </>
      )}

      <h2 className="text-lg font-semibold">Todos los portales</h2>
      <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-4">
        {otros.map((p) => (
          <PortalCard
            key={p.id}
            portal={p}
            onToggleFav={toggleFavorito}
            onRemove={removePortal}
          />
        ))}
      </div>
    </div>
  );
}

function PortalCard({
  portal,
  onToggleFav,
  onRemove,
}: {
  portal: Portal;
  onToggleFav: (id: string) => void;
  onRemove: (id: string) => void;
}) {
  return (
    <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-4 flex flex-col gap-2">
      <div className="flex items-start justify-between">
        <h3 className="font-semibold text-sm">{portal.nombre}</h3>
        <div className="flex items-center gap-1">
          <button
            onClick={() => onToggleFav(portal.id)}
            className="p-1 rounded hover:bg-slate-100 dark:hover:bg-slate-700"
          >
            <Star
              className={`w-4 h-4 ${portal.favorito ? 'fill-amber-400 text-amber-400' : 'text-slate-400'}`}
            />
          </button>
          {portal.personalizado && (
            <button
              onClick={() => onRemove(portal.id)}
              className="p-1 rounded hover:bg-red-100 dark:hover:bg-red-900 text-red-500"
            >
              <Trash2 className="w-4 h-4" />
            </button>
          )}
        </div>
      </div>
      <p className="text-xs text-slate-500 flex-1">{portal.descripcion}</p>
      <a
        href={portal.url}
        target="_blank"
        rel="noopener noreferrer"
        className="flex items-center gap-1 text-xs text-blue-600 hover:text-blue-700 mt-1"
      >
        <ExternalLink className="w-3 h-3" />
        Abrir portal
      </a>
    </div>
  );
}
