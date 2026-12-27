"""Regenerate the checked-in Xcode project using only the standard library."""
from pathlib import Path
import json, plistlib, os
os.chdir(Path(__file__).resolve().parent)
objects={}
def ident(name):
 import hashlib
 return hashlib.sha256(name.encode()).hexdigest()[:24].upper()
def add(tag,isa,**kw):
 key=ident(tag)
 objects[key]=dict(isa=isa,**kw)
 return key
def configs(name,settings):
 ids=[]
 for kind in ['Debug','Release']:
  config=dict(settings)
  config.update(SWIFT_OPTIMIZATION_LEVEL='-Onone' if kind=='Debug' else '-O',DEBUG_INFORMATION_FORMAT='dwarf',ENABLE_TESTABILITY='YES' if kind=='Debug' else 'NO')
  ids.append(add(name+kind,'XCBuildConfiguration',buildSettings=config,name=kind))
 return add(name+'config','XCConfigurationList',buildConfigurations=ids,defaultConfigurationIsVisible=0,defaultConfigurationName='Release')
files={}
for f,typ in [('Pidge.swift','sourcecode.swift'),('Views.swift','sourcecode.swift'),('App.swift','sourcecode.swift'),('Assets.xcassets','folder.assetcatalog'),('pigeon.png','image.png'),('received.wav','audio.wav'),('typing.wav','audio.wav'),('dm-received.wav','audio.wav'),('dm-typing.wav','audio.wav'),('Pigeon-Credits.txt','text')]:
 files[f]=add(f,'PBXFileReference',path=f,lastKnownFileType=typ,sourceTree='<group>')
targets=[]
products=[]
for mac in [False,True]:
 name='Pidge' if mac else 'Pidge Home'
 platform='macosx' if mac else 'iphoneos'
 plist=dict(CFBundleName='$(PRODUCT_NAME)',CFBundleExecutable='$(EXECUTABLE_NAME)',CFBundleIdentifier='$(PRODUCT_BUNDLE_IDENTIFIER)',CFBundlePackageType='APPL',CFBundleInfoDictionaryVersion='6.0',CFBundleShortVersionString='1.0',CFBundleVersion='2')
 if mac:plist.update(LSMinimumSystemVersion='$(MACOSX_DEPLOYMENT_TARGET)',NSHighResolutionCapable=True,NSPrincipalClass='NSApplication')
 else:plist.update(UILaunchScreen={},UIRequiresFullScreen=True,UIStatusBarHidden=True,UIViewControllerBasedStatusBarAppearance=True,UISupportedInterfaceOrientations=['UIInterfaceOrientationLandscapeLeft','UIInterfaceOrientationLandscapeRight','UIInterfaceOrientationPortrait','UIInterfaceOrientationPortraitUpsideDown'],NSPhotoLibraryUsageDescription='Choose pictures to share on Pidge.')
 info=platform+'.plist'
 Path(info).write_bytes(plistlib.dumps(plist))
 product=add(name+'product','PBXFileReference',explicitFileType='wrapper.application',includeInIndex=0,path=name+'.app',sourceTree='BUILT_PRODUCTS_DIR')
 products.append(product)
 phases=[]
 for kind in ['Sources','Frameworks','Resources']:
  refs=[add(name+f,'PBXBuildFile',fileRef=ref) for f,ref in files.items() if kind==('Sources' if f.endswith('.swift') else 'Resources')]
  phases.append(add(name+kind,'PBX'+kind+'BuildPhase',buildActionMask=2147483647,files=refs,runOnlyForDeploymentPostprocessing=0))
 settings=dict(PRODUCT_NAME=name,PRODUCT_BUNDLE_IDENTIFIER='net.pidgehouse.mac' if mac else 'net.pidgehouse.home',SWIFT_VERSION='5.0',ASSETCATALOG_COMPILER_APPICON_NAME='AppIcon',INFOPLIST_FILE=info,SDKROOT=platform,CODE_SIGN_STYLE='Automatic',LD_RUNPATH_SEARCH_PATHS='$(inherited) @executable_path/'+('../Frameworks' if mac else 'Frameworks'),ENABLE_USER_SCRIPT_SANDBOXING='YES')
 if mac:settings.update(MACOSX_DEPLOYMENT_TARGET='12.0',ARCHS='arm64',CODE_SIGN_IDENTITY='-',SUPPORTED_PLATFORMS='macosx')
 else:settings.update(IPHONEOS_DEPLOYMENT_TARGET='15.0',TARGETED_DEVICE_FAMILY='2',SUPPORTED_PLATFORMS='iphoneos iphonesimulator',SUPPORTS_MACCATALYST='NO')
 targets.append(add(name,'PBXNativeTarget',name=name,productName=name,productReference=product,productType='com.apple.product-type.application',buildConfigurationList=configs(name,settings),buildPhases=phases,buildRules=[],dependencies=[]))
grp=add('group','PBXGroup',sourceTree='<group>',children=list(files.values())+[add('products','PBXGroup',name='Products',sourceTree='<group>',children=products)])
root=add('root','PBXProject',mainGroup=grp,targets=targets,productRefGroup=ident('products'),buildConfigurationList=configs('project',dict(CLANG_ENABLE_MODULES='YES',SWIFT_COMPILATION_MODE='wholemodule')),compatibilityVersion='Xcode 14.0',developmentRegion='en',knownRegions=['en','Base'],projectDirPath='',projectRoot='',attributes=dict(BuildIndependentTargetsInParallel='YES'))
def encode(x):
 if isinstance(x,dict):return '{\n'+''.join(str(k)+' = '+encode(v)+';\n' for k,v in x.items())+'}'
 if isinstance(x,list):return '('+''.join(encode(i)+',' for i in x)+')'
 return json.dumps(x)
folder=Path('Pidge.xcodeproj')
folder.mkdir(exist_ok=True)
(folder/'project.pbxproj').write_text('// !$*UTF8*$!\n'+encode(dict(archiveVersion=1,classes={},objectVersion=56,objects=objects,rootObject=root))+'\n')

