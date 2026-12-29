from __future__ import annotations
import math
class Filters923Error(ValueError):
    def __init__(self,code:str,message:str)->None: super().__init__(message); self.code=code
class Filters923:
    def __init__(self,sample_rate_hz:float=48000.0,lp_cutoff_hz:float=1000.0,hp_cutoff_hz:float=200.0)->None:
        if not math.isfinite(sample_rate_hz) or sample_rate_hz<=0.0: raise Filters923Error("invalid_sample_rate","Ongeldige sample_rate_hz.")
        if not (0.0<lp_cutoff_hz<0.5*sample_rate_hz) or not (0.0<hp_cutoff_hz<0.5*sample_rate_hz): raise Filters923Error("invalid_cutoff","Cutoff buiten (0, Nyquist).")
        self.sample_rate_hz=float(sample_rate_hz); self.lp_cutoff_hz=float(lp_cutoff_hz); self.hp_cutoff_hz=float(hp_cutoff_hz)
        self.lp_state=0.0; self.hp_lp_state=0.0
    def reset(self)->None: self.lp_state=0.0; self.hp_lp_state=0.0
    def process_lp(self,x:float)->float:
        if not math.isfinite(x): raise Filters923Error("invalid_input","Ingangssample niet eindig.")
        alpha=math.exp(-2.0*math.pi*self.lp_cutoff_hz/self.sample_rate_hz)
        self.lp_state=(1.0-alpha)*x+alpha*self.lp_state
        return self.lp_state
    def process_hp(self,x:float)->float:
        if not math.isfinite(x): raise Filters923Error("invalid_input","Ingangssample niet eindig.")
        alpha=math.exp(-2.0*math.pi*self.hp_cutoff_hz/self.sample_rate_hz)
        self.hp_lp_state=(1.0-alpha)*x+alpha*self.hp_lp_state
        return x-self.hp_lp_state
