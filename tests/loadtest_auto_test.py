# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Uendeligh
"""Missing/wrong telemetry must not certify a trial. No hardware used."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from fm1_loadtest import auto_validate, auto_result

def rejects(fn):
    try: fn()
    except (ValueError, RuntimeError): return
    raise AssertionError('invalid trial accepted')

valid={'version':1,'state':20,'scene':5,'mood':0,'bpm':80,'bass_speed':0,'bass_sound':36,'play_sound':35,
       'dirty':0,'chord':4,'stopped':0,'drone':40,'echo':40,'rv_type':0,'bypass':0}
auto_validate(valid,20)
rejects(lambda:auto_validate({},20))
rejects(lambda:auto_validate({'version':1,'state':0},0))
for field, value in [('version',0),('state',0),('scene',4),('bass_sound',0),('bpm',40),('chord',0),('drone',0)]:
    rejects(lambda f=field,v=value:auto_validate(dict(valid,**{f:v}),20))
rows=[{'t':i,'xruns':8,'cpu':60,'peak':70,'mx':90,'voices':12,'fps':20} for i in range(60)]
assert auto_result(rows,7,65)['xruns_including_transition']==1
assert auto_result(rows,8,65)['xruns_including_transition']==0
rejects(lambda:auto_result([],8,65))
rejects(lambda:auto_result(rows[:2],8,65))
rejects(lambda:auto_result([dict(r,xruns=3) for r in rows],8,65))
rejects(lambda:auto_result([dict(r,xruns=16383) for r in rows],16383,65))
print('auto validation ok')

# Exercise the real driver over a fake MIDI boundary: no device or wall-clock waits.
import contextlib
import io
import json
import tempfile
from unittest.mock import patch
import mido
import fm1_loadtest as driver

class Wire:
    def __init__(self, fault=None):
        self.fault=fault; self.now=0.; self.tick=0.; self.report=False; self.pending=[]; self.gate=False
        self.state=0; self.started=False; self.profile_seen=False
        self.original=dict(valid,state=0,scene=1,bpm=150,bass_sound=0,play_sound=0,chord=2,stopped=1)
    def __enter__(self): return self
    def __exit__(self,*args): pass
    def sleep(self,dt):
        self.now+=dt
        if self.report and self.now-self.tick>=1:
            self.tick=self.now
            for n,v in ((19,5 if self.state in (2,3) else max(0,(self.state-10)//2)),(20,60),(21,70),
                        (22,90),(23,0),(24,8),(25,12),(26,20),(27,0)):
                self.pending.append(mido.Message('control_change',channel=15,control=n,value=v))
    def send(self,msg):
        n,v=msg.control,msg.value
        if n==119:
            if v==126: self.gate=True
            elif v==125: self.gate=False
            elif v in (0,127): self.report=(v==127 and self.fault!='no_hud')
            elif v==124 and self.fault!='old':
                r=dict(self.original)
                if self.state:
                    r.update(state=self.state,stopped=0)
                    if self.state>=10:
                        r.update(valid,scene=(self.state-10)//2,state=self.state,rv_type=4 if self.state&1 else 0)
                if self.fault=='bad_profile' and self.state>=10: r['bass_sound']=0
                if self.fault=='bad_restore' and not self.state and self.profile_seen: r['bpm']=80
                r['bpm_hi']=r['bpm']//128; r['bpm']%=128; r['snow_ghosts']=0
                for c in [18]+[k for k in driver.AUTO_FIELDS if k not in (18,17)]+[17]:
                    self.pending.append(mido.Message('control_change',channel=15,control=c,value=r[driver.AUTO_FIELDS[c]]))
        elif n==113 and self.gate:
            if v==0: self.state=0
            elif v==1 and not self.state: self.state=1; self.started=True
            elif v>=10: self.state=v; self.profile_seen=True
    def iter_pending(self):
        got=self.pending; self.pending=[]
        return iter(got)

for fault in (None,'old','bad_profile','no_hud','bad_restore'):
    wire=Wire(fault)
    with tempfile.TemporaryDirectory() as folder, \
         patch.object(mido,'open_output',return_value=wire), patch.object(mido,'open_input',return_value=wire), \
         patch.object(driver.time,'monotonic',side_effect=lambda:wire.now), patch.object(driver.time,'sleep',side_effect=wire.sleep), \
         contextlib.redirect_stdout(io.StringIO()):
        if fault:
            rejects(lambda:driver.run_auto('test',folder,'sounds',65))
        else:
            assert driver.run_auto('test',folder,'sounds',65)==0
        record=json.loads(Path(folder,'auto.json').read_text())
        if fault=='old':
            assert not wire.started and not record['session_started']
        elif fault=='bad_restore':
            assert not record['restored'] and record['error']
        else:
            assert record['restored']
        if fault is None:
            assert len(record['results'])==12 and record['error'] is None
        assert wire.state==0 and not wire.report and not wire.gate
print('auto driver lifecycle ok')
