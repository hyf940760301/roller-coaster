import subprocess as sp, sys, numpy as np, json
for name in sys.argv[1:]:
 info=json.loads(sp.check_output(['ffprobe','-loglevel','error','-show_streams','-show_format','-of','json',name]))
 v,a=info['streams']
 print(name, v['width'], v['height'],v['avg_frame_rate'],v['nb_frames'],v['duration'],v['color_space'],a['channels'],a['sample_rate'],a['duration'],info['format']['size'],flush=True)
 assert v['avg_frame_rate']=='60/1' and v['nb_frames']=='1200' and abs(float(a['duration'])-20)<.025
 pts=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','packet=pts_time','-of','csv=p=0',name]).decode().splitlines()
 assert len(pts)==1200 and max(abs(i/60-t) for i,t in enumerate(sorted(map(float,pts))))<.00001
 proc=sp.Popen(['ffmpeg','-loglevel','error','-xerror','-i',name,'-vf','scale=192:96:flags=area,format=gray','-f','rawvideo','-'],stdout=sp.PIPE)
 grid=np.frombuffer(proc.stdout.read(),dtype='uint8').reshape(-1,96,192)
 assert len(grid)==1200 and proc.wait()==0
 lum=grid.mean(axis=(1,2))
 dif=np.abs(np.diff(grid.astype('float32'),axis=0)).mean(axis=(1,2))
 print('frame mean luma min max',lum.min(),lum.max(),'max differential',abs(np.diff(lum)).max(),'at',abs(np.diff(lum)).argmax())
 print('frame MAD min max median',dif.min(),dif.max(),np.median(dif),'peaks',np.argsort(-dif)[:10],flush=True)
 assert dif[:1168].min()>0 and lum[:1168].min()>1 and lum[-1]<9
