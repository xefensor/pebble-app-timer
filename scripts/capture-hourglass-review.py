"""Matched before/after real Timer native captures on isolated QEMU flash."""
import argparse, hashlib, json, os, time, uuid, zipfile
from pathlib import Path
from PIL import Image, ImageChops
from pebble_tool.commands.base import PebbleCommand
from pebble_tool.commands.install import ToolAppInstaller
from pebble_tool.commands.emucontrol import send_data_to_qemu
from libpebble2.protocol.apps import AppRunState, AppRunStateStart, AppRunStateStop
from libpebble2.protocol.system import TimeMessage, SetUTC
from libpebble2.communication.transports.qemu.protocol import QemuButton,QemuContentSize,QemuTimeFormat
from libpebble2.services.screenshot import Screenshot
from libpebble2.services.appmessage import AppMessageService, Uint8, Uint32, CString

out=Path(os.environ['QA_OUT'])
platform=os.environ['PLATFORM']; round_watch=platform=='gabbro'
pbw=Path(os.environ['PEBBLE_PBW'])
uuid_timer=uuid.UUID('50e9ef12-a5ab-4369-a3b5-3447bfba5151')
size=(260,260) if round_watch else (200,228)
area=(63,140,165,203) if round_watch else (37,103,130,194)
blue=(85,170,255)
sha=lambda data:hashlib.sha256(data).hexdigest()
archive_hash=sha(pbw.read_bytes())
native=out/'native.pbw'
with zipfile.ZipFile(pbw) as source,zipfile.ZipFile(native,'w') as destination:
    keys=[key for key in source.namelist() if key.startswith(platform+'/')]
    payload={key:sha(source.read(key)) for key in keys}
    for key in ['appinfo.json',*keys]:
        destination.writestr(key,source.read(key))
class Connection(PebbleCommand):
    valid_connections={'emulator'}
command=Connection();command._set_debugging(0)
p=command._connect(argparse.Namespace(v=0,emulator=platform,sdk=None,vnc=False,sunlight=False))
message=AppMessageService(p)
records={}
def on_message(transaction, app, data):
    if app!=uuid_timer or 1000 not in data:return
    records[int(data[1021])]=data
    message.send_message(uuid_timer,{1014:CString(data[1001]),1015:Uint32(data[1002]),1020:Uint32(data[1020])})
message.register_handler('appmessage',on_message)
def snapshot():
    records.clear()
    message.send_message(uuid_timer,{1017:Uint8(1),1019:Uint32(0)})
    for _ in range(120):
        if len(records)==8:break
        time.sleep(.05)
    assert len(records)==8,records
    return {i:{k:v.get(k) for k in (1001,1003,1011,1012,1022)} for i,v in records.items()}
def launch():
    p.send_packet(AppRunState(data=AppRunStateStart(uuid=uuid_timer)));time.sleep(.65)
def stop():
    p.send_packet(AppRunState(data=AppRunStateStop(uuid=uuid_timer)));time.sleep(.3)
def install(bundle):
    ToolAppInstaller(p,str(bundle),quiet=True).install();launch()
def tap(name,n=1):
    for _ in range(n):
        send_data_to_qemu(p.transport,QemuButton(state=int(getattr(QemuButton.Button,name))))
        time.sleep(.05)
        send_data_to_qemu(p.transport,QemuButton(state=0));time.sleep(.38)
ANCHOR=1796994900
def clock(offset=0):
    p.send_packet(TimeMessage(message=SetUTC(unix_time=ANCHOR+offset,utc_offset=0,tz_name='UTC')))
    time.sleep(.2)
def shot(name):
    image=Image.frombytes('RGB',size,b''.join(Screenshot(p).grab_image()))
    png=out/(name+'.png');image.save(png)
    return image
def tally(image,color):
    roi=image.crop(area)
    return sum(pixel==color for pixel in roi.getdata())
try:
    clock()
    send_data_to_qemu(p.transport,QemuContentSize(size=2))
    send_data_to_qemu(p.transport,QemuTimeFormat(is_24_hour=True))
    install(Path(os.environ['QA_FIXTURE']));stop();install(native)
    original=snapshot()
    for i,secs in enumerate((540,300,120)):
        assert original[i][1003]=='active' and original[i][1011]==ANCHOR+secs and original[i][1022]==600,original
    assert original[3][1003]=='paused' and original[3][1012]==300
    examples={}
    for i,name in enumerate(('elapsed-80','elapsed-50','elapsed-10','paused-halfway')):
        tap('Select');clock()
        frame=shot(name)
        if i<3:
            assert tally(frame,blue)>150,(platform,name)
            probes=[frame]
            for sample in (1,2):
                time.sleep(1.05)
                probes.append(shot(f'{name}-tick-{sample}'))
            if i==1:
                assert any(ImageChops.difference(frame.crop(area),later.crop(area)).getbbox()
                    for later in probes[1:]),'running glass never updated'
            examples[name]={'sandPixels':tally(frame,blue),'candidatePbwSha256':archive_hash}
        else:
            time.sleep(1.45);later=shot('paused-halfway-later')
            assert ImageChops.difference(frame.crop(area),later.crop(area)).getbbox() is None,'paused glass moved'
            assert tally(frame,(255,170,0))>100,'paused amber sand absent'
        tap('Back')
        if i<3:tap('Down')
    assert snapshot()==original,'preview must not change any timer owner state'
    report={'result':'PASS','pbwSha256':archive_hash,'platform':platform,'matches':examples,
            'nativePayloadSha256':payload,'pausedStatic':True,'ownerMetadataUnchanged':True}
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n')
    print(report,flush=True)
finally:
    try:p.transport.close()
    except AttributeError:pass
