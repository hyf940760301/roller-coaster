#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <chrono>
#include "giants.h"
#include "breakers.h"
using Clock=std::chrono::steady_clock;
auto baseTime=Clock::now();
double elapsed(){return chrono::duration<double>(Clock::now()-baseTime).count();}
static id<MTLDevice> dev;
static id<MTLCommandQueue> queueX;
static id<MTLLibrary> lib;
static id<MTLComputePipelineState> calc(NSString* name){
 NSError *err=nil;
 auto q=[dev newComputePipelineStateWithFunction:[lib newFunctionWithName:name] error:&err];
 if(!q){NSLog(@"%@ %@",name,err);exit(1);}return q;
}
static int msaa;
static id<MTLRenderPipelineState> pipe(NSString *vs,NSString *ps,bool blend=false){
 MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];
 d.vertexFunction=[lib newFunctionWithName:vs];d.fragmentFunction=[lib newFunctionWithName:ps];
 d.rasterSampleCount=msaa;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
 auto c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA16Float;
 if(blend){c.blendingEnabled=YES;c.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;c.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}
 NSError *err=nil;auto p=[dev newRenderPipelineStateWithDescriptor:d error:&err];if(!p){NSLog(@"%@ %@",vs,err);exit(1);}return p;
}
static id<MTLDepthStencilState> depthMode(bool read,bool write){
 MTLDepthStencilDescriptor *d=[MTLDepthStencilDescriptor new];
 d.depthCompareFunction=read?MTLCompareFunctionLessEqual:MTLCompareFunctionAlways;d.depthWriteEnabled=write;
 return [dev newDepthStencilStateWithDescriptor:d];
}
static id<MTLTexture> tex(int w,int h,int samples=1,bool depth=false,bool volume=false){
 auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:depth?MTLPixelFormatDepth32Float:(volume?MTLPixelFormatRGBA8Unorm:MTLPixelFormatRGBA16Float) width:w height:h mipmapped:NO];
 if(volume){d.textureType=MTLTextureType3D;d.depth=w;}
 else if(samples>1){d.textureType=MTLTextureType2DMultisample;d.sampleCount=samples;}
 d.storageMode=MTLStorageModePrivate;
 d.usage=(depth||samples>1)?MTLTextureUsageRenderTarget:(MTLTextureUsage)(MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite|(volume?0:MTLTextureUsageRenderTarget));
 auto t=[dev newTextureWithDescriptor:d];if(!t){fprintf(stderr,"tex fail\n");exit(2);}return t;
}
static void dispatch(id<MTLComputeCommandEncoder> enc,int w,int h,int depth=1){
 [enc dispatchThreads:MTLSizeMake(w,h,depth) threadsPerThreadgroup:depth==1?MTLSizeMake(16,8,1):MTLSizeMake(4,4,4)];[enc endEncoding];
}
static void check(id<MTLCommandBuffer> cmd){
 [cmd waitUntilCompleted];if(cmd.error){NSLog(@"%@",cmd.error);exit(1);}
}
int main(int argc,char**argv){@autoreleasepool{
 if(argc<8){fprintf(stderr,"usage: render W H FPS START COUNT STRIDE SAMPLES [density] [AA] [BGdiv]\n");return 2;}
 int w=atoi(argv[1]),h=atoi(argv[2]),fps=atoi(argv[3]),start=atoi(argv[4]),count=atoi(argv[5]),stride=atoi(argv[6]),ns=atoi(argv[7]);
 float density=argc>8?atof(argv[8]):1;msaa=argc>9?atoi(argv[9]):1;int bgdiv=argc>10?atoi(argv[10]):2;
 dev=MTLCreateSystemDefaultDevice();if(!dev){fprintf(stderr,"no Metal device\n");return 1;}queueX=[dev newCommandQueue];
 NSError *err=nil;
 NSString *src=[NSString stringWithContentsOfFile:@"ink.metal" encoding:NSUTF8StringEncoding error:&err];
 for(NSString *name in @[@"current", @"sunset"]){
   NSString *file=[name stringByAppendingString:@".metal"];
   NSString *fn=[NSString stringWithContentsOfFile:file encoding:NSUTF8StringEncoding error:nullptr];
   if(fn)src=[src stringByReplacingOccurrencesOfString:[@"//include_" stringByAppendingString:name] withString:fn];
 }
 lib=[dev newLibraryWithSource:src options:nil error:&err];
 if(err)NSLog(@"%@",err);if(!lib)return 1;
 auto setField=calc(@"field"),bg=calc(@"paint"),bloom=calc(@"bloom"),finish=calc(@"finish"),sumPass=calc(@"accumulate");
 auto sky=pipe(@"bgvert",@"bgfrag"),mesh=pipe(@"surface",@"shade",true),levi=pipe(@"animal",@"pigment",true),point=pipe(@"droplet",@"pigment",true);
 auto depth0=depthMode(false,false),depth1=depthMode(true,true),depth2=depthMode(true,false);
 int dim=160;
 auto noise=tex(dim,dim,1,false,true),atmos=tex(w/bgdiv,h/bgdiv),depth=tex(w,h,msaa,true),resolved=tex(w,h),sampled=msaa>1?tex(w,h,msaa):resolved,total=tex(w,h);
 id<MTLTexture> b[4];for(int i=0;i<4;i++)b[i]=tex(w>>(i+1),h>>(i+1));
 auto pre=[queueX commandBuffer];auto enc=[pre computeCommandEncoder];[enc setComputePipelineState:setField];[enc setTexture:noise atIndex:0];dispatch(enc,dim,dim,dim);[pre commit];
 initpath();buildTrack();auto guides=generateGuide();
 auto track=[dev newBufferWithBytes:geometry.data() length:sizeof(Vert)*geometry.size() options:MTLResourceStorageModeShared];
 size_t num=geometry.size();geometry.clear();geometry.shrink_to_fit();
 auto guide=[dev newBufferWithBytes:guides.data() length:sizeof(V4)*guides.size() options:MTLResourceStorageModeShared];
 makeDrops(density);breakers(density);
 const int nb=684;
 auto bin=[](float z){return clamp(int((326-z)*2),0,nb-1);};
 int bins[nb+1]={},cursor[nb+1]={};
 for(auto &p:drops)bins[bin(p.p.z)+1]++;for(int i=1;i<=nb;i++)bins[i]+=bins[i-1];
 copy(bins,bins+nb,cursor);
 auto cloud=[dev newBufferWithLength:max(size_t(32),drops.size()*sizeof(Drop)) options:MTLResourceStorageModeShared];
 Drop *dst=(Drop*)cloud.contents;for(auto &p:drops)dst[cursor[bin(p.p.z)]++]=p;
 fprintf(stderr,"%.2fs: %zu points, %zu rail triangles\n",elapsed(),drops.size(),num/3);drops.clear();drops.shrink_to_fit();
 check(pre);
 const int slots=3;
 id<MTLBuffer> output[slots];
 id<MTLCommandBuffer> pending[slots]={};
 for(int k=0;k<slots;k++)output[k]=[dev newBufferWithLength:w*h*4 options:MTLResourceStorageModeShared];
 auto save=[&](int k){
   check(pending[k]);if(fwrite(output[k].contents,1,w*h*4,stdout)!=w*h*4)exit(6);
 };
 double go=elapsed();
 for(int fr=0;fr<count+slots;fr++){@autoreleasepool{
   int slot=fr%slots;
   if(fr>=slots){save(slot);pending[slot]=nil;}
   if(fr>=count)continue;
   int fi=start+fr*stride;
   float time=fi/float(fps);
   auto cmd=[queueX commandBuffer];pending[slot]=cmd;
   View view={};
   for(int k=0;k<ns;k++){
    float dx=ns==1?0.f:(((k*(ns-1))%ns+.5f)/ns-.5f)*1.42f/w,dy=ns==1?0.f:((k+.5f)/ns-.5f)*1.42f/h;
    float t=time+(((k+.5f)/ns)-.5f)*.26f/fps;
    view=gaze(t,w,h,dx,dy);view.settings.z=k;view.settings.w=ns;
    makeFish(t);giants(t,view);
    auto animalData=sorted.empty()?nil:[dev newBufferWithBytes:sorted.data() length:sorted.size()*sizeof(Drop) options:MTLResourceStorageModeShared];
    auto fishData=fish.empty()?nil:[dev newBufferWithBytes:fish.data() length:fish.size()*sizeof(Vert) options:MTLResourceStorageModeShared];
    if(k==0){
    auto skyView=gaze(time,w,h,0,0);
    enc=[cmd computeCommandEncoder];[enc setComputePipelineState:bg];[enc setTexture:atmos atIndex:0];[enc setTexture:noise atIndex:1];
    [enc setBytes:&skyView length:sizeof(View) atIndex:0];[enc setBuffer:guide offset:0 atIndex:1];dispatch(enc,w/bgdiv,h/bgdiv);
    }
    MTLRenderPassDescriptor *pass=[MTLRenderPassDescriptor renderPassDescriptor];
    auto c=pass.colorAttachments[0];c.texture=sampled;c.loadAction=MTLLoadActionDontCare;c.storeAction=msaa>1?MTLStoreActionMultisampleResolve:MTLStoreActionStore;
    if(msaa>1)c.resolveTexture=resolved;
    pass.depthAttachment.texture=depth;pass.depthAttachment.clearDepth=1;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
    auto r=[cmd renderCommandEncoderWithDescriptor:pass];
    [r setVertexBytes:&view length:sizeof(View) atIndex:0];[r setFragmentBytes:&view length:sizeof(View) atIndex:0];
    [r setFragmentTexture:atmos atIndex:0];[r setFragmentTexture:noise atIndex:1];[r setVertexTexture:noise atIndex:1];
    [r setRenderPipelineState:sky];[r setDepthStencilState:depth0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [r setRenderPipelineState:mesh];[r setDepthStencilState:depth1];[r setVertexBuffer:track offset:0 atIndex:1];
    [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:num];
    if(fish.size()){[r setVertexBuffer:fishData offset:0 atIndex:1];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:fish.size()];}
    if(!sorted.empty()){
      [r setRenderPipelineState:levi];[r setDepthStencilState:depth2];[r setVertexBuffer:animalData offset:0 atIndex:1];
      [r drawPrimitives:MTLPrimitiveTypePoint vertexStart:0 vertexCount:sorted.size()];
    }
    int lo=bins[bin(view.pos.z+67)],hi=bins[bin(view.pos.z-10)+1];
    if(hi>lo){
      [r setRenderPipelineState:point];[r setDepthStencilState:depth2];[r setVertexBuffer:cloud offset:0 atIndex:1];
      [r drawPrimitives:MTLPrimitiveTypePoint vertexStart:lo vertexCount:hi-lo];
    }
    [r endEncoding];
    enc=[cmd computeCommandEncoder];[enc setComputePipelineState:sumPass];[enc setTexture:resolved atIndex:0];[enc setTexture:total atIndex:1];
    [enc setBytes:&view length:sizeof(View) atIndex:0];dispatch(enc,w,h);
   }
   for(int j=0;j<4;j++){enc=[cmd computeCommandEncoder];[enc setComputePipelineState:bloom];[enc setTexture:j==0?total:b[j-1] atIndex:0];[enc setTexture:b[j] atIndex:1];dispatch(enc,(int)b[j].width,(int)b[j].height);}
   enc=[cmd computeCommandEncoder];[enc setComputePipelineState:finish];[enc setTexture:total atIndex:0];
   for(int j=0;j<4;j++)[enc setTexture:b[j] atIndex:j+1];
   [enc setBytes:&view length:sizeof(View) atIndex:0];[enc setBuffer:output[slot] offset:0 atIndex:1];dispatch(enc,w,h);
   [cmd commit];
   if(fr%10==0||fr==count-1)fprintf(stderr,"frame %d of %d @%.2fs, %.1f ms/frame\n",fr+1,count,elapsed(),1000*(elapsed()-go)/(fr+1));
 }}
 fprintf(stderr,"Done in %.2fs\n",elapsed());
}return 0;}
