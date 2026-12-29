from __future__ import annotations
import math
NUM_BANDS=10
class Ffb907AError(ValueError):
    def __init__(self,code:str,message:str)->None: super().__init__(message); self.code=code
class FixedFilterBank907A:
    def __init__(self,sample_rate_hz:float=48000.0)->None:
        if not math.isfinite(sample_rate_hz) or sample_rate_hz<=0.0: raise Ffb907AError("invalid_sample_rate","Ongeldige sample_rate_hz.")
        self.sample_rate_hz=float(sample_rate_hz); self.gains=[1.0]*NUM_BANDS
    def set_band_gain(self,band:int,gain:float)->None:
        if not isinstance(band,int) or isinstance(band,bool) or not (0<=band<NUM_BANDS): raise Ffb907AError("invalid_band",f"Band moet in 0..9 liggen, kreeg {band!r}")
        if not math.isfinite(gain) or gain<0.0 or gain>1.0: raise Ffb907AError("invalid_parameter",f"Gain moet in [0, 1] liggen, kreeg {gain!r}")
        self.gains[band]=float(gain)
    def process_sample_gains_only(self,x:float)->float:
        if not math.isfinite(x): raise Ffb907AError("invalid_input","Ingangssample niet eindig.")
        avg_gain=sum(self.gains)/float(NUM_BANDS)
        return x*avg_gain
