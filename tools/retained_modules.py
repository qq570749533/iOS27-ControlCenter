"""Physical archive validation, not runtime hiding or a UI-only allowlist."""
from pathlib import Path
import json,hashlib,plistlib
from package import THIRD_PARTY_BUNDLES, REMOVED_HELPERS
ROOT=Path(__file__).resolve().parents[1]
def verify_retained_entries(entries,prefix):
 base=prefix+'Library/ControlCenter/Bundles/'
 modules={n[len(base):].split('/')[0] for n in entries if n.startswith(base) and n[len(base):].split('/')[0].endswith('.bundle')}
 for bundle in THIRD_PARTY_BUNDLES:
  assert bundle not in modules,f'removed third-party bundle returned: {bundle}'
 assert prefix+'usr/bin/CADebugHelper' not in entries,'deleted frame-rate helper returned'
 for helper in REMOVED_HELPERS:
  assert prefix+'usr/local/bin/'+helper not in entries,'removed CLI helper returned'
 reports=json.loads((ROOT/'Vendor/retained-seven.json').read_text())
 record=next(r for r in reports if r['prefix']==prefix)
 removed={m['bundle'] for m in record['removed_modules']};assert len(removed)==23
 for name in entries:
  assert not any(name==base+bundle or name.startswith(base+bundle+'/') for bundle in removed),'removed module resource returned'
 return {'third_party_bundles':0,'removed_module_trees_absent':23,'frame_rate_helper_absent':True,'kept_helpers_present':False}
def test():
 from package import BASELINES,deb_members,archive,control_version,serialize_release_control,should_drop_baseline_entry
 reports=[]
 for arch,prefix,digest in BASELINES:
  raw=(ROOT/f'Vendor/baseline-{arch}.deb').read_bytes();assert hashlib.sha256(raw).hexdigest()==digest
  members=deb_members(raw);raw_data=archive(next(v for k,v in members.items() if k.startswith('data.tar')))
  data={k:v for k,v in raw_data.items() if not should_drop_baseline_entry(k)}
  report=verify_retained_entries(data,prefix)
  folder=prefix+'Library/MobileSubstrate/DynamicLibraries/'
  for obsolete in ('C27ConnectivityFive.dylib','C27PowerMenu.dylib','C27PowerMenu.plist'):
   assert folder+obsolete not in data,'obsolete input provider retained'
  control=archive(next(v for k,v in members.items() if k.startswith('control.tar')))
  baseline_metadata=control['control'][1]
  assert control_version(baseline_metadata)==b'1.0'
  # Round-trip the exact control archive that the packager passes to write_deb.
  release_metadata=archive(serialize_release_control(control))['control'][1]
  assert control_version(release_metadata)==b'2.0.33'
  assert control['control'][1]==baseline_metadata
  assert (b'\n'+release_metadata).replace(b'\nVersion: 2.0.33\n',b'\nVersion: 1.0\n',1)==b'\n'+baseline_metadata
  # Poison the input with a removed module registration and ensure failure.
  bad=dict(data);name=prefix+'Library/ControlCenter/Bundles/'+next(iter(set(m['bundle'] for m in json.loads((ROOT/'Vendor/retained-seven.json').read_text())[0]['removed_modules'])))+'/Info.plist'
  bad[name]=next(iter(data.values()))
  try:verify_retained_entries(bad,prefix)
  except AssertionError:pass
  else:raise AssertionError('reintroduced module was accepted')
  # Poison the input with a dropped third-party bundle and ensure failure.
  bad=dict(data);bad[prefix+'Library/ControlCenter/Bundles/'+THIRD_PARTY_BUNDLES[0]+'/Info.plist']=next(iter(data.values()))
  try:verify_retained_entries(bad,prefix)
  except AssertionError:pass
  else:raise AssertionError('dropped third-party bundle was accepted')
  reports.append({'arch':arch,**report,'reintroduction_negative_rejected':True})
 print('THIRD_PARTY_MODULES_DROPPED_VERIFIED',json.dumps(reports))
if __name__=='__main__':test()
