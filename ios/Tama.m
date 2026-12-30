#import <UIKit/UIKit.h>
#import <WebKit/WebKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <CommonCrypto/CommonDigest.h>
#include <minizip/unzip.h>
#include "../mac/models.h"

extern int beginGame(int,unsigned char *,int,const char *);
extern void saveGame(int);
extern int tickGame(int,int,unsigned char *,int *);
extern int takePixAudio(int16_t *,int);

static BOOL possible(unsigned long n) {
    for(int i=0;i<MODEL_COUNT;i++)if(n==sizes[i])return YES;
    return NO;
}
static int identify(NSData *data) {
    if(!possible(data.length))return -1;
    unsigned char hash[32]; char hex[65];
    CC_SHA256(data.bytes,(CC_LONG)data.length,hash);
    for(int i=0;i<32;i++)snprintf(hex+2*i,3,"%02X",hash[i]);
    for(int i=0;i<MODEL_COUNT;i++)if(data.length==sizes[i]&&!strcmp(hashes[i],hex))return i;
    return -1;
}
static NSURL *slot(NSURL *dir,int i){return [dir URLByAppendingPathComponent:@(names[i])];}
static __uint128_t installImage(NSData *data,NSURL *dir){
    int i=identify(data);
    if(i<0)return 0;
    NSURL *url=slot(dir,i);
    if(![data writeToURL:url options:NSDataWritingAtomic error:nil])return 0;
    [url setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:nil];
    return ((__uint128_t)1)<<i;
}
// No archive member name is ever used as a path.
static __uint128_t importFile(NSURL *url,NSURL *dir){
    NSNumber *size=nil;
    if(![url getResourceValue:&size forKey:NSURLFileSizeKey error:nil]||size.unsignedLongLongValue>536870912)return 0;
    unzFile zip=unzOpen(url.fileSystemRepresentation);
    if(!zip){
        if(!possible(size.unsignedLongValue))return 0;
        return installImage([NSData dataWithContentsOfURL:url],dir);
    }
    __uint128_t added=0,remaining=536870912;
    int entries=0;
    for(int rc=unzGoToFirstFile(zip);rc==UNZ_OK && ++entries<=4096;rc=unzGoToNextFile(zip)){
        @autoreleasepool {
            unz_file_info info;
            if(unzGetCurrentFileInfo(zip,&info,NULL,0,NULL,0,NULL,0)!=UNZ_OK)break;
            unsigned long n=info.uncompressed_size;
            if(!possible(n)||(info.flag&1))continue;
            if(n>remaining)break;
            remaining-=n;
            if(unzOpenCurrentFile(zip)!=UNZ_OK)continue;
            NSMutableData *image=[NSMutableData dataWithLength:n];
            unsigned offset=0;
            while(offset<n){
                int got=unzReadCurrentFile(zip,(unsigned char*)image.mutableBytes+offset,(unsigned)(n-offset));
                if(got<=0)break;
                offset+=got;
            }
            if(unzCloseCurrentFile(zip)==UNZ_OK&&offset==n)added|=installImage(image,dir);
        }
    }
    unzClose(zip);
    return added;
}

@interface Tama : UIViewController <WKScriptMessageHandler,WKNavigationDelegate,UIDocumentPickerDelegate>
@property(nonatomic,strong) WKWebView *web;
@property(nonatomic,strong) NSURL *dir;
@property(nonatomic) BOOL live,busy;
@end
@implementation Tama
-(void)viewDidLoad {
    [super viewDidLoad];
    self.dir=[[[NSFileManager defaultManager] URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject URLByAppendingPathComponent:@"Tama" isDirectory:YES];
    [[NSFileManager defaultManager] createDirectoryAtURL:self.dir withIntermediateDirectories:YES attributes:nil error:nil];
    self.view.backgroundColor=[UIColor colorWithRed:0.65 green:0.93 blue:0.89 alpha:1];
    WKWebViewConfiguration *cfg=[WKWebViewConfiguration new];
    [cfg.userContentController addScriptMessageHandler:self name:@"tama"];
    cfg.mediaTypesRequiringUserActionForPlayback=WKAudiovisualMediaTypeNone;
    self.web=[[WKWebView alloc] initWithFrame:CGRectZero configuration:cfg];
    self.web.navigationDelegate=self;
    self.web.opaque=NO;
    self.web.backgroundColor=UIColor.clearColor;
    self.web.scrollView.scrollEnabled=NO;
    self.web.scrollView.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    self.web.translatesAutoresizingMaskIntoConstraints=NO;
    [self.view addSubview:self.web];
    UILayoutGuide *safe=self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [self.web.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [self.web.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],
        [self.web.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [self.web.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor]]];
    NSURL *dir=[NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"Art"];
    [self.web loadFileURL:[dir URLByAppendingPathComponent:@"index.html"] allowingReadAccessToURL:dir];
}
-(void)js:(NSString*)s{[self.web evaluateJavaScript:s completionHandler:nil];}
-(void)library:(NSString*)hint {
    __uint128_t bits=0;
    for(int i=0;i<MODEL_COUNT;i++){
        NSNumber *n=nil;
        if([slot(self.dir,i) getResourceValue:&n forKey:NSURLFileSizeKey error:nil]&&n.intValue==sizes[i])bits|=((__uint128_t)1)<<i;
    }
    [self js:[NSString stringWithFormat:@"window.extraBits=%llu;library(%llu,'%@')",(unsigned long long)(bits>>51),(unsigned long long)(bits&((1ULL<<51)-1)),hint]];
}
-(void)webViewWebContentProcessDidTerminate:(WKWebView*)web{
    if(self.live)saveGame(1);
    self.live=NO;
    [web reload];
}
-(void)documentPicker:(UIDocumentPickerViewController*)controller didPickDocumentsAtURLs:(NSArray<NSURL *>*)urls{
    self.busy=YES;
    [self js:@"loadingFiles(true)"];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        __uint128_t seen=0;
        for(NSURL *file in urls)@autoreleasepool{
            BOOL scoped=[file startAccessingSecurityScopedResource];
            seen|=importFile(file,self.dir);
            if(scoped)[file stopAccessingSecurityScopedResource];
        }
        int count=__builtin_popcountll(seen)+__builtin_popcountll(seen>>64);
        dispatch_async(dispatch_get_main_queue(),^{
            self.busy=NO;
            [self js:@"loadingFiles(false)"];
            [self library:count?[NSString stringWithFormat:@"%d firmware files ready",count]:@"No matching firmware found. Choose a BIN or ZIP."];
        });
    });
}
-(void)userContentController:(WKUserContentController*)controller didReceiveScriptMessage:(WKScriptMessage*)m{
    if(!m.frameInfo.mainFrame||![m.body isKindOfClass:NSString.class]||![m.body length]||self.busy)return;
    NSString *s=m.body;
    switch([s characterAtIndex:0]){
    case 'L':[self library:@""];break;
    case 'O':{
        if(self.live||self.presentedViewController)break;
        UIDocumentPickerViewController *p=[[UIDocumentPickerViewController alloc] initForOpeningContentTypes:@[UTTypeData] asCopy:YES];
        p.delegate=self;p.allowsMultipleSelection=YES;
        [self presentViewController:p animated:YES completion:nil];
        break;
    }
    case 'B':{
        int i=[s substringFromIndex:1].intValue;
        if(i<0||i>=MODEL_COUNT||self.live)break;
        NSMutableData *data=[NSMutableData dataWithContentsOfURL:slot(self.dir,i)];
        self.live=identify(data)==i&&beginGame(i,data.mutableBytes,(int)data.length,self.dir.fileSystemRepresentation);
        [self js:self.live?@"started()":@"missing()"];
        break;
    }
    case 'F':{
        int ms=0,keys=0,hz=0;
        if(!self.live||sscanf(s.UTF8String+1,"%d,%d",&ms,&keys)!=2||ms<1||ms>500)break;
        static unsigned char buf[32768];static int16_t samples[4096];
        int len=tickGame(ms,keys,buf,&hz);
        if(len<=0||len>sizeof buf){saveGame(1);self.live=NO;[self js:@"missing()"];break;}
        NSString *pixels=[[NSData dataWithBytes:buf length:len]base64EncodedStringWithOptions:0];
        int n=takePixAudio(samples,MIN(ms*32,4096));
        NSString *sound=@"";
        if(n>0&&n<=4096)sound=[NSString stringWithFormat:@"pixSound(%d,'%@');",n,[[NSData dataWithBytes:samples length:n*2]base64EncodedStringWithOptions:0]];
        [self js:[NSString stringWithFormat:@"frame(%d,'%@');%@",hz,pixels,sound]];
        break;
    }
    case 'S':if(self.live)saveGame(0);break;
    case 'E':if(self.live)saveGame(1);self.live=NO;break;
    }
}
@end

@interface App : UIResponder <UIApplicationDelegate>
@property(nonatomic,strong) UIWindow *window;
@property(nonatomic,strong) Tama *tama;
@end
@implementation App
-(BOOL)application:(UIApplication*)app didFinishLaunchingWithOptions:(NSDictionary*)options{
    self.window=[[UIWindow alloc]initWithFrame:UIScreen.mainScreen.bounds];
    self.tama=[Tama new];
    self.window.rootViewController=self.tama;
    [self.window makeKeyAndVisible];
    return YES;
}
-(void)applicationWillResignActive:(UIApplication*)app{
    if(self.tama.live){[self.tama js:@"freezePet()"];saveGame(0);}
}
-(void)applicationDidBecomeActive:(UIApplication*)app{
    if(self.tama.live)[self.tama js:@"resumePet()"];
}
-(void)applicationWillTerminate:(UIApplication*)app{if(self.tama.live)saveGame(1);}
@end
int main(int argc,char *argv[]){
    @autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass(App.class));}
}
