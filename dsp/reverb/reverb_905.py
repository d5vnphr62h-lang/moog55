from __future__ import annotations
import math
class Reverb905Error(ValueError):
    def __init__(self,code:str,message:str)->None: super().__init__(message); self.code=code
class Reverb905:
    def __init__(self,delay_samples:int=1200,feedback:float=0.5,mix:float=0.3)->None:
        if delay_samples<1: raise Reverb905Error("invalid_parameter","delay_samples moet >= 1 zijn.")
        if not (0.0<=feedback<1.0) or not (0.0<=mix<=1.0): raise Reverb905Error("invalid_parameter","feedback in [0,1) en mix in [0,1].")
        self.buffer=[0.0]*delay_samples; self.idx=0; self.feedback=float(feedback); self.mix=float(mix)
    def process_sample(self,x:float)->float:
        if not math.isfinite(x): raise Reverb905Error("invalid_input","Ingangssample niet eindig.")
        wet=self.buffer[self.idx]; self.buffer[self.idx]=x+self.feedback*wet
        self.idx=(self.idx+1)%len(self.buffer)
        return (1.0-self.mix)*x+self.mix*wet
