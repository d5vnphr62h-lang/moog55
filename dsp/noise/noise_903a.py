from __future__ import annotations
class Noise903A:
    def __init__(self,seed:int=123456789)->None:
        self.state=seed&0xFFFFFFFF; self.b0=self.b1=self.b2=0.0
    def next_white(self)->float:
        self.state=(1664525*self.state+1013904223)&0xFFFFFFFF
        return (self.state/2147483648.0)-1.0
    def next_pink(self)->float:
        white=self.next_white()
        self.b0=0.99765*self.b0+white*0.0990460
        self.b1=0.96300*self.b1+white*0.2965164
        self.b2=0.57000*self.b2+white*1.0526913
        return (self.b0+self.b1+self.b2+white*0.1848)*0.15
