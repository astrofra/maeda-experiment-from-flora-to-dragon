#include "canvas.hpp"
#include <CoreText/CoreText.h>
#include <ImageIO/ImageIO.h>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <type_traits>

namespace live {
namespace {
struct Release {
    void operator()(CFTypeRef object) const { if (object) CFRelease(object); }
};
template <class T> using CF = std::unique_ptr<typename std::remove_pointer<T>::type, Release>;

CF<CGMutablePathRef> contourPath(const Scene& scene) {
    CF<CGMutablePathRef> path(CGPathCreateMutable());
    CGPathMoveToPoint(path.get(), nullptr, scene.contour[0].a.x, scene.contour[0].a.y);
    for (const Cubic& c : scene.contour)
        CGPathAddCurveToPoint(path.get(), nullptr, c.b.x,c.b.y,c.c.x,c.c.y,c.d.x,c.d.y);
    if (scene.sealed == 1) CGPathCloseSubpath(path.get());
    return path;
}

struct Loops {
    CF<CGMutablePathRef> building = CF<CGMutablePathRef>(CGPathCreateMutable());
    CF<CGPathRef> solid;
};

void collect(void* info, const CGPathElement* element) {
    auto& loops = *static_cast<Loops*>(info);
    const CGPoint* p = element->points;
    CGMutablePathRef path = loops.building.get();
    switch (element->type) {
    case kCGPathElementMoveToPoint: CGPathMoveToPoint(path,nullptr,p[0].x,p[0].y); break;
    case kCGPathElementAddLineToPoint: CGPathAddLineToPoint(path,nullptr,p[0].x,p[0].y); break;
    case kCGPathElementAddQuadCurveToPoint: CGPathAddQuadCurveToPoint(path,nullptr,p[0].x,p[0].y,p[1].x,p[1].y); break;
    case kCGPathElementAddCurveToPoint: CGPathAddCurveToPoint(path,nullptr,p[0].x,p[0].y,p[1].x,p[1].y,p[2].x,p[2].y); break;
    case kCGPathElementCloseSubpath:
        CGPathCloseSubpath(path);
        if (loops.solid) {
            CF<CGPathRef> joined(CGPathCreateCopyByUnioningPath(loops.solid.get(),path,false));
            if (joined) loops.solid = std::move(joined);
        } else loops.solid.reset(CGPathCreateCopy(path));
        loops.building.reset(CGPathCreateMutable());
        break;
    }
}

CF<CGPathRef> solidPetal(CGPathRef outline) {
    CF<CGPathRef> strip(CGPathCreateCopyByStrokingPath(outline,nullptr,1,kCGLineCapRound,kCGLineJoinRound,2));
    CF<CGPathRef> joined(CGPathCreateCopyByUnioningPath(outline,strip.get(),false));
    CF<CGPathRef> normalized(CGPathCreateCopyByNormalizing(joined ? joined.get() : outline,false));
    Loops loops;
    if (normalized) CGPathApply(normalized.get(),&loops,collect);
    return std::move(loops.solid);
}

void setColor(CGContextRef context, host::Color c, double opacity, bool stroke) {
    if (stroke) CGContextSetRGBStrokeColor(context,c.r/255.,c.g/255.,c.b/255.,opacity);
    else CGContextSetRGBFillColor(context,c.r/255.,c.g/255.,c.b/255.,opacity);
}
}

Canvas::Canvas() : pixels(side * side, 0), context(nullptr) {
    CF<CGColorSpaceRef> colorSpace(CGColorSpaceCreateWithName(kCGColorSpaceSRGB));
    context = CGBitmapContextCreate(pixels.data(),side,side,8,side * sizeof(std::uint32_t),
        colorSpace.get(),static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedFirst) | kCGBitmapByteOrder32Little);
    if (!context) throw std::runtime_error("Cannot create the live vector canvas");
    CGContextTranslateCTM(context,0,side);
    CGContextScaleCTM(context,1,-1);
    CGContextSetLineCap(context,kCGLineCapRound);
    CGContextSetLineJoin(context,kCGLineJoinRound);
}

Canvas::~Canvas() { CGContextRelease(context); }

void Canvas::draw(const Scene& scene, double echo) {
    const bool afterimage = echo < 1;
    const auto path = contourPath(scene);
    CF<CGPathRef> solid;
    if (!afterimage && scene.fill > 0 && scene.instructions) solid = solidPetal(path.get());
    if (afterimage) CGContextSetBlendMode(context,kCGBlendModePlusLighter);
    for (const Pose& pose : scene.poses) {
        CGContextSaveGState(context);
        CGContextTranslateCTM(context,pose.center.x,pose.center.y);
        CGContextRotateCTM(context,pose.angle);
        CGContextScaleCTM(context,pose.scale,pose.scale);
        if (!afterimage && scene.fill > 0) {
            setColor(context,pose.color,scene.fill * .90,false);
            CGContextAddPath(context,solid ? solid.get() : path.get());
            if (solid) CGContextFillPath(context); else CGContextEOFillPath(context);
        }
        CGContextSetLineWidth(context,2.15 / pose.scale);
        const double edge = afterimage ? echo : .38 + .62 * (1 - scene.fill);
        setColor(context,pose.color,edge,true);
        CGContextAddPath(context,path.get());
        CGContextStrokePath(context);
        CGContextRestoreGState(context);
    }
    if (afterimage) CGContextSetBlendMode(context,kCGBlendModeNormal);
}

void Canvas::label(const char* message, double x, double y, double size, double alpha) {
    CF<CFStringRef> text(CFStringCreateWithCString(nullptr,message,kCFStringEncodingUTF8));
    CF<CTFontRef> font(CTFontCreateUIFontForLanguage(kCTFontUIFontSystem,size,nullptr));
    CF<CGColorRef> color(CGColorCreateGenericRGB(.9,.89,.86,alpha));
    const void* keys[] = {kCTFontAttributeName,kCTForegroundColorAttributeName};
    const void* values[] = {font.get(),color.get()};
    CF<CFDictionaryRef> attributes(CFDictionaryCreate(nullptr,keys,values,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks));
    CF<CFAttributedStringRef> styled(CFAttributedStringCreate(nullptr,text.get(),attributes.get()));
    CF<CTLineRef> line(CTLineCreateWithAttributedString(styled.get()));
    CGContextSaveGState(context);
    CGContextTranslateCTM(context,x,y);
    CGContextScaleCTM(context,1,-1);
    CGContextSetTextMatrix(context,CGAffineTransformIdentity);
    CGContextSetTextPosition(context,0,0);
    CTLineDraw(line.get(),context);
    CGContextRestoreGState(context);
}

void Canvas::render(const Studio& studio, bool interface, bool icon) {
    CGContextSaveGState(context);
    if (icon) {
        CGContextClearRect(context,CGRectMake(0,0,side,side));
        CF<CGPathRef> silhouette(CGPathCreateWithRoundedRect(CGRectMake(56,56,side-112,side-112),178,178,nullptr));
        CGContextAddPath(context,silhouette.get());
        CGContextClip(context);
    }
    CGContextSetRGBFillColor(context,0,0,0,1);
    CGContextFillRect(context,CGRectMake(0,0,side,side));
    for (const Echo& e : studio.echoes()) {
        const double life = std::max(0.0,1 - (studio.now() - e.born)/2.8);
        if (life > 0) draw(e.scene,.17*life*life);
    }
    draw(studio.scene(),1);
    const auto& incision = studio.stroke();
    if (incision.size() > 1) {
        CGContextSetLineWidth(context,1.25);
        CGContextSetRGBStrokeColor(context,.98,.91,.85,.58);
        CGContextMoveToPoint(context,incision.front().x,incision.front().y);
        for (Point p : incision) CGContextAddLineToPoint(context,p.x,p.y);
        CGContextStrokePath(context);
    }
    if (interface) {
        label("?",side-33,35,19,.62);
        const double fade = std::max(0.0,std::min(1.0,(7 - studio.now()) / 2));
        if (fade > 0)
            label("Déplacer  ·  Glisser pour inciser  ·  Glisser bouton droit pour déployer  ·  Clic droit pour remplir",
                  29,side-26,15,.64*fade);
    }
    CGContextRestoreGState(context);
}

void Canvas::save(const std::string& path) {
    CF<CGImageRef> image(CGBitmapContextCreateImage(context));
    CF<CFURLRef> url(CFURLCreateFromFileSystemRepresentation(nullptr,reinterpret_cast<const UInt8*>(path.data()),path.size(),false));
    if (!image || !url) throw std::runtime_error("Cannot prepare PNG: " + path);
    CF<CGImageDestinationRef> out(CGImageDestinationCreateWithURL(url.get(),CFSTR("public.png"),1,nullptr));
    if (!out) throw std::runtime_error("Cannot write PNG: " + path);
    CGImageDestinationAddImage(out.get(),image.get(),nullptr);
    if (!CGImageDestinationFinalize(out.get())) throw std::runtime_error("Cannot finalize PNG: " + path);
}
}
