import { useEffect } from 'react';
import { useNavigate } from 'react-router-dom';
import { initSqliteSchema } from '@/db/storage';

export function SplashPage() {
  const navigate = useNavigate();
  useEffect(() => {
    initSqliteSchema();
    const t = setTimeout(() => navigate('/app/dashboard'), 1200);
    return () => clearTimeout(t);
  }, [navigate]);

  return <div className="flex min-h-screen items-center justify-center bg-gradient-to-br from-slate-900 to-slate-700 text-white"><div className="text-center"><h1 className="text-5xl font-semibold">LexOS</h1><p className="mt-2 text-slate-300">Escritorio jurídico inteligente</p></div></div>;
}
