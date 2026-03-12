import { useEffect } from 'react';
import { useNavigate } from 'react-router-dom';
import { Scale } from 'lucide-react';

export default function Splash() {
  const navigate = useNavigate();

  useEffect(() => {
    const timer = setTimeout(() => navigate('/'), 1200);
    return () => clearTimeout(timer);
  }, [navigate]);

  return (
    <div className="h-screen flex flex-col items-center justify-center bg-slate-900 text-white">
      <div className="animate-pulse flex flex-col items-center gap-4">
        <Scale className="w-20 h-20 text-blue-400" />
        <h1 className="text-5xl font-bold tracking-wider">LexOS</h1>
        <p className="text-slate-400 text-lg">Escritorio Juridico Digital</p>
      </div>
    </div>
  );
}
