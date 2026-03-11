import { Navigate, createBrowserRouter } from 'react-router-dom';
import { AppLayout } from './shell';
import { SplashPage } from '@/features/dashboard/SplashPage';
import { DashboardPage } from '@/features/dashboard/DashboardPage';
import { PortalesPage } from '@/features/portales/PortalesPage';
import { ExpedientesPage } from '@/features/expedientes/ExpedientesPage';
import { EditorPage } from '@/features/editor/EditorPage';
import { CalendarioPage } from '@/features/calendario/CalendarioPage';
import { CalculadoraPage } from '@/features/calculadora/CalculadoraPage';
import { AsistenteIaPage } from '@/features/asistente-ia/AsistenteIaPage';
import { FirmaDigitalPage } from '@/features/firma-digital/FirmaDigitalPage';
import { ConectividadPage } from '@/features/conectividad/ConectividadPage';
import { AjustesPage } from '@/features/ajustes/AjustesPage';

export const router = createBrowserRouter([
  { path: '/', element: <SplashPage /> },
  {
    path: '/app',
    element: <AppLayout />,
    children: [
      { index: true, element: <Navigate to="dashboard" replace /> },
      { path: 'dashboard', element: <DashboardPage /> },
      { path: 'portales', element: <PortalesPage /> },
      { path: 'expedientes', element: <ExpedientesPage /> },
      { path: 'editor', element: <EditorPage /> },
      { path: 'calendario', element: <CalendarioPage /> },
      { path: 'calculadora', element: <CalculadoraPage /> },
      { path: 'asistente-ia', element: <AsistenteIaPage /> },
      { path: 'firma-digital', element: <FirmaDigitalPage /> },
      { path: 'conectividad', element: <ConectividadPage /> },
      { path: 'ajustes', element: <AjustesPage /> }
    ]
  }
]);
