// PATCH /rest/v1/plants for Edit plant (FR-A04): the user's session, the four fields only, the same rules as the create form, and a
// clear answer when no row was visible (NFR-06). Fake fetch only; no backend.
import { createRealPlants } from '../plants/realPlants';
import { PlantsError } from '../plants/types';

const BASE = 'https://x.supabase.co';
const ID = '6f1c2a3e-0000-4000-8000-000000000001';
const edit = { name: 'Basil', locationType: 'balcony' as const, area: 'Kitchen', soilType: 'sand' as const };
const jsonRes = (status: number, body: unknown) => new Response(JSON.stringify(body), { status, headers: { 'Content-Type': 'application/json' } });
const mk = (fetchImpl: jest.Mock) => createRealPlants({ baseUrl: BASE, publishableKey: 'pk', getAccessToken: async () => 'user-jwt', handOff: async () => undefined, fetchImpl: fetchImpl as unknown as typeof fetch });

describe('real updatePlant: PATCH as the user (FR-A04, NFR-06)', () => {
  test('sends PATCH to plants?id=eq.<id> with the user token and returns the row; only the four fields are in the body', async () => {
    const f = jest.fn(async () => jsonRes(200, [{ id: ID }]));
    await mk(f).updatePlant(ID, edit);
    const [url, init] = f.mock.calls[0] as unknown as [string, RequestInit];
    expect(url).toBe(`${BASE}/rest/v1/plants?id=eq.${ID}`);
    expect(init.method).toBe('PATCH');
    expect((init.headers as Record<string, string>).Authorization).toBe('Bearer user-jwt');
    expect((init.headers as Record<string, string>).Prefer).toBe('return=representation');
    expect(JSON.parse(init.body as string)).toEqual({ name: 'Basil', location_type: 'balcony', area: 'Kitchen', soil_type: 'sand' });
  });

  test('an empty answer (no row visible to the user) is not_found', async () => {
    await expect(mk(jest.fn(async () => jsonRes(200, []))).updatePlant(ID, edit)).rejects.toMatchObject({ code: 'not_found' });
  });

  test('the rules of the create form are checked before any request: empty name, empty room or area, unknown location or soil', async () => {
    const f = jest.fn();
    const svc = mk(f);
    await expect(svc.updatePlant(ID, { ...edit, name: '  ' })).rejects.toBeInstanceOf(PlantsError);
    await expect(svc.updatePlant(ID, { ...edit, area: '' })).rejects.toBeInstanceOf(PlantsError);
    await expect(svc.updatePlant(ID, { ...edit, locationType: 'roof' as never })).rejects.toBeInstanceOf(PlantsError);
    await expect(svc.updatePlant(ID, { ...edit, soilType: 'mud' as never })).rejects.toBeInstanceOf(PlantsError);
    expect(f).not.toHaveBeenCalled();
  });

  test('a server error is network, a rejected write (400, e.g. a check constraint) is unknown; nothing is reported as saved', async () => {
    await expect(mk(jest.fn(async () => jsonRes(500, {}))).updatePlant(ID, edit)).rejects.toMatchObject({ code: 'network' });
    await expect(mk(jest.fn(async () => jsonRes(400, { code: '23514' }))).updatePlant(ID, edit)).rejects.toMatchObject({ code: 'unknown' });
  });
});
