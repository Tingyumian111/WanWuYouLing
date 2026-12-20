// The 52-second film score. Node only, no samples, downloads or dependencies.
const fs = require('fs')
const rate = 44100, frames = 52 * rate, pi = Math.PI, tau = 2 * pi
const left = new Float32Array(frames), right = new Float32Array(frames)
let seed = 73129
function noise() {
  seed = 16807 * seed % 2147483647
  return (seed / 1073741824) - 1
}
const freq = midi => 440 * 2 ** ((midi - 69) / 12)
function voice(start, seconds, pan, gain, wave) {
  const i0 = Math.round(start * rate)
  const n = Math.min(frames - i0, Math.round(seconds * rate))
  const gl = Math.sqrt((1 - pan) / 2) * gain
  const gr = Math.sqrt((1 + pan) / 2) * gain
  for (let j = 0; j < n; ++j) {
    const v = wave(j / rate, j / n)
    left[i0 + j] += v * gl
    right[i0 + j] += v * gr
  }
}
function pluck(start, key, length, gain, pan, softness = 1) {
  const pitch = freq(key)
  voice(start, length, pan, gain, (t,u) => {
    const angle = tau * (t * pitch + .008 * Math.sin(24*t))
    const bell = Math.sin(angle) + .3 * Math.sin(angle*2.001) * Math.exp(-4*t) +
      .12 * Math.sin(angle*3.006) * Math.exp(-7*t) + .045*Math.sin(angle*5.1)*Math.exp(-12*t)
    const transient = noise() * .038 * Math.exp(-96*t)
    return (bell + transient) * (1 - Math.exp(-t*170/softness)) * Math.exp(-u*4.4) * Math.min(1,(1-u)*8)
  })
}
function pad(start,key,pan,level) {
  const p = tau*freq(key)
  voice(start,5.55,pan,level,(t,u) => {
    const a = p*t + .07*Math.sin(4.1*t)
    return (Math.sin(a) + .48*Math.sin(a*.997) + .25*Math.sin(2*a)) * Math.sin(u*pi)**1.6
  })
}
const bars = [
  [38,50,57,64,66], [33,45,52,59,64], [35,47,54,61,66], [31,43,50,57,62],
  [38,50,57,62,66], [30,42,49,57,64], [31,43,50,59,66], [33,45,52,62,64],
  [35,47,54,62,66], [30,42,49,61,64], [31,43,50,57,62], [33,45,52,59,64],
  [38,50,57,64,69], [35,47,54,62,66], [31,43,50,57,64], [38,50,57,62,66]
]
for (let i = 0; i < bars.length; i++) {
  const start = .2 + i*3.15, chord = bars[i]
  pad(start,chord[0],-.14,.095)
  pad(start+.03,chord[2],.34,.045)
  pad(start+.18,chord[3],-.37,.026)
  for (let j=0;j<5;j++) {
    const pl = [1,2,4,3,2][j]
    pluck(start+[0,.396,.79,1.56,2.357][j] + .013*noise(),chord[pl],3.8,
      [ .145,.089,.075,.086,.062 ][j],(i%2?1:-1)*.36+noise()*.21,2.3)
  }
}
const melody = [
  [1.0,69],[1.78,74],[2.36,76],[3.18,73],[4.2,69],[4.43,74],[4.86,78],
  [6.88,76],[7.61,74],[9.7,71],[10.48,69],
  [11.70,74],[12.01,78],[12.42,81],[13.62,78],[14.43,76],[15.2,74],
  [17.3,69],[17.63,73],[18.3,76],[19.35,74],[20.11,71],[21.7,69],
  [23.7,69],[24.1,74],[24.5,76],[25.35,78],[26.91,74],[28.3,73],
  [30.0,69],[31.21,71],[31.69,74],[32.0,78],[32.44,81],
  [34.12,78],[35.85,76],[36.61,74],[37.0,76],[38.61,69],
  [39.31,74],[39.52,78],[39.8,81],[41.8,78],[42.6,76],[43.55,74],
  [45.35,71],[46.07,69],[47.44,62],[47.77,69],[48.22,74],[48.65,76],[49.0,78]
]
for (const [t,k] of melody) pluck(t,k,3.25+noise()*.4,.108+noise()*.015,.07+.16*noise(),1.5)
// Calls heard across the clearing and a soft breeze in two independent bands.
for (const [t,pan] of [[.36,-.64],[5.48,.65],[9.16,-.25],[16.07,.55],[21.9,-.63],[28.9,.53],[35,-.37],[41.39,.72],[49.6,-.63]]) {
  let key=1450+noise()*160
  for (let i=0;i<3;i++) {
    const n=key+i*166
    voice(t+[0,.203,.52][i],.145,pan,.021,(s,u) =>
      Math.sin(tau*(n*s+330*s*Math.sin(18*s)))*Math.sin(pi*u)**2)
  }
}
for (const pan of [-.78,.78]) {
  let a=0,b=0
  voice(0,52,pan,.17,(t,u) => {
    const v=noise()
    a+=.022*(v-a)
    b+=.004*(v-b)
    return (a-b)*(.63+.17*Math.sin(t*.47)+.17*Math.sin(t*1.19+pan))
  })
}
for (const side of [left,right]) {
  for (const [delay,gain] of [[.169,.155],[.277,.108],[.383,.067],[.632,.102]]) {
    const offset=Math.round((delay+.008*noise())*rate)
    for (let i=offset;i<frames;i++) side[i]+=side[i-offset]*gain
  }
}
const bytes=Buffer.alloc(44+frames*4)
bytes.write('RIFF',0);bytes.writeUInt32LE(bytes.length-8,4);bytes.write('WAVEfmt ',8)
bytes.writeUInt32LE(16,16);bytes.writeUInt16LE(1,20);bytes.writeUInt16LE(2,22)
bytes.writeUInt32LE(rate,24);bytes.writeUInt32LE(rate*4,28);bytes.writeUInt16LE(4,32)
bytes.writeUInt16LE(16,34);bytes.write('data',36);bytes.writeUInt32LE(bytes.length-44,40)
let peak=0
for(let i=0;i<frames;i++) peak=Math.max(peak,Math.abs(left[i]),Math.abs(right[i]))
for(let i=0;i<frames;i++){
  const env=Math.min(1,i/rate/.55,(frames-i)/rate/2.25)
  for (let j=0;j<2;j++) bytes.writeInt16LE(Math.round(27000/peak*env*(j?right[i]:left[i])),44+4*i+2*j)
}
fs.mkdirSync('.lab',{recursive:true})
fs.writeFileSync('.lab/song.wav',bytes)
