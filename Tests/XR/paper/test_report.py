"""Offline checks, no cartridge or player files."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from report import score,previews
from combine import merge
from sweep import routes

CASE=dict(case='field-e0',name='field',entry='0',region='Test',kind='field',story='0')
EXIT={'code':0}


def frame(i, **values):
    r=dict(vi=i,x=i,y=0,z=0,script=0,fresh=1,ready=1,left=200,right=200,stereo=1,tx=0,ty=0,tz=0)
    for k in 'rc':
        for j in range(16):r[k+str(j)]=int(j%5==0)
    r.update(values)
    return {k:str(v) for k,v in r.items()}


def data(n=60):return [frame(i) for i in range(n)]


def check(frames,draws=None,actors=None,log=''):
    return score(CASE,frames,EXIT,actors or [],draws or [],log)


class Sweeps(unittest.TestCase):
    def test_routes(self):
        a=list(routes(None,False,False))
        b=list(routes(None,False,True))
        self.assertEqual(len(set(r['name'] for r in a)),411)
        self.assertEqual(len(a),412)
        self.assertEqual(len(b),1272)
        self.assertEqual(len({(r['name'],r['entry']) for r in b}),len(b))
        self.assertEqual(len(list(routes(None,True,True))),1324)
        self.assertTrue(all(r['entry'] in r['entries'].split() for r in b))
        self.assertEqual(len([r for r in b if r['kind']=='opening']),1)

    def test_stable_motion(self):
        self.assertEqual(check([frame(i,c12=i*5) for i in range(70)])['status'],'stable')
        self.assertEqual(check([frame(i,r12=i*.2) for i in range(70)])['status'],'review')
        self.assertTrue(check([frame(i,ready=0) for i in range(70)])['camera_alert'])
        self.assertEqual(check([frame(i,ready=int(i>=18)) for i in range(70)])['status'],'stable')

    def test_stale_and_static(self):
        self.assertEqual(check([frame(i,fresh=0) for i in range(60)])['status'],'unreached')
        self.assertEqual(check([frame(i,x=1) for i in range(60)])['status'],'limited')
        self.assertEqual(check(data(3))['status'],'limited')
        self.assertEqual(check([frame(i,stereo=0) for i in range(60)])['status'],'limited')

    def test_cut_and_replay(self):
        a=check([frame(i,c12=i*5,script=1) for i in range(50)])
        self.assertTrue(a['camera_alert'])
        self.assertEqual(a['script_travel'],245)
        b=check(data())
        self.assertEqual(merge([a,b])['status'],'review')
        self.assertEqual(merge([check([]),b])['status'],'stable')

    def test_confirmed_cutaway_and_reacquisition(self):
        shot='Hybrid framing area=2 map=3 entry=0 door=0 cutaway=1'
        pan=[frame(i,script=1,ready=0) for i in range(30,90)]
        end=[frame(i,r12=55) for i in range(90,130)]
        trace=data(30)+pan+end
        self.assertFalse(check(trace,log=shot)['camera_alert'])
        self.assertTrue(check(trace)['camera_alert'])
        self.assertTrue(check(data(30)+end,log=shot)['camera_alert'])
        self.assertTrue(check(trace+[frame(130,r12=59)],log=shot)['camera_alert'])
        legacy='Hybrid locked area=2 samples=90'
        self.assertTrue(check(data(),log=legacy)['timeout_lock'])
        self.assertFalse(check(data(),log=legacy+' scripted=0')['timeout_lock'])
        self.assertTrue(check(data(),log=legacy+' scripted=1')['camera_alert'])

    def test_actors(self):
        draw=dict(slot='2',id='7',reason='above',hidden='0',eyes='3',shadow='0',
                  first='10',last='23',frames='12',y='220')
        self.assertEqual(check(data(),[draw,dict(draw,shadow='1')])['actor_alerts'],1)
        self.assertEqual(check(data(),[dict(draw,eyes='0')])['actor_alerts'],0)
        self.assertEqual(check(data(),[dict(draw,frames='1')])['brief'],1)
        npc=dict(slot='2',id='7',sprite_samples='10',start='6',end='35')
        hidden=dict(draw,hidden='1',eyes='0')
        self.assertEqual(check(data(),[hidden],[npc])['possible_overhide'],1)
        self.assertEqual(check(data(),[dict(hidden,y='-999',reason='deep')],[npc])['actor_alerts'],0)

    def test_opening(self):
        raw=[frame(i,script=1,ready=0,tx=550 if i<300 else 250,
                   ty=0 if i<300 else 30,tz=20 if i<300 else -80) for i in range(500)]
        case=dict(CASE,kind='opening')
        parked=[dict(slot='0',id='0',reason=reason,shadow=s,hidden='1',eyes='0',frames='15')
                for reason in ('mail-wait','mail-exit') for s in ('0','1')]
        self.assertEqual(score(case,raw,EXIT,[],parked,'')['status'],'opening_ok')
        self.assertEqual(score(case,raw,EXIT,[],parked[1:],'')['status'],'limited')
        self.assertEqual(score(case,raw,EXIT,[],parked,'Hybrid locked area=0 samples=90')['status'],'review')

    def test_preview(self):
        with TemporaryDirectory() as tmp:
            p=Path(tmp)
            (p/'eye-60.rgba').write_bytes(b'\x01\x02\x03\xff'*(320*240))
            self.assertEqual(previews(p),previews(p))
            self.assertTrue((p/'eye-60.png').is_file())


if __name__=='__main__':unittest.main()
