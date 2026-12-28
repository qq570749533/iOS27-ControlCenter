// Local loaded-controller plates only; never discover views through a window.
static char c27OptionColorKey, c27OptionRegistryKey;
@interface C27OptionColorLease : NSObject
@property(nonatomic,weak) UIView *surface;
@property(nonatomic,weak) UIView *owner;
@property(nonatomic,weak) UIView *root;
@property(nonatomic,weak) UIView *scope;
@property(nonatomic,weak) C27GlassBinding *binding;
@property(nonatomic,strong) UIColor *saved;
@property(nonatomic) BOOL material;
@property(nonatomic) BOOL explicitRing;
- (void)restore;
@end
@implementation C27OptionColorLease
- (void)restore {
    if (_saved && [_surface.backgroundColor isEqual:UIColor.clearColor])
        _surface.backgroundColor=_saved;
    _saved=nil;
}
- (void)dealloc { [self restore]; }
@end
static BOOL C27OptionRound(UIView *v) {
    if (!C27GlassFiniteRect(v.bounds) || !isfinite(v.layer.cornerRadius)) return NO;
    CGFloat w=v.bounds.size.width,h=v.bounds.size.height;
    if (fabs(w-h)>2 || w<28 || w>110) return NO;
    if (v.layer.cornerRadius>=MIN(w,h)*0.45-1) return YES;
    UIView *p=v.superview;
    return p && C27GlassIs(p,"CCUIRoundButton") &&
        (p.clipsToBounds || p.layer.masksToBounds || p.layer.cornerRadius>=MIN(w,h)*0.45-1);
}
static BOOL C27OptionCapsuleSlider(UIView *v) {
    if (!C27GlassFiniteRect(v.bounds) || !isfinite(v.layer.cornerRadius)) return NO;
    CGFloat w=v.bounds.size.width,h=v.bounds.size.height;
    return w>=36 && w<=140 && h>=80 && h>w*1.4 &&
        (v.layer.cornerRadius>=w*0.35 || v.clipsToBounds || v.layer.masksToBounds);
}
// Expanded auxiliary / third-party sliders (brightness side rails, a ringtone
// rail injected beside volume) keep a squarer native corner (~0.23-0.26 of
// width, below the capsule gate above) and can exceed 140pt wide on Pro Max.
// Recognise them structurally instead of by class name: a tall vertical track
// with a solid/material base plus a percent label or light fill, either inside
// the candidate or as siblings of a full-size track child. A known native
// slider anywhere in that evidence vetoes the match, so wrappers around the
// system rail are never double-plated.
static BOOL C27OptionSolidBase(UIView *v) {
    CGFloat r,g,b,a;
    UIColor *color=[v.backgroundColor resolvedColorWithTraitCollection:v.traitCollection];
    if ([color getRed:&r green:&g blue:&b alpha:&a] && a>0.01) return YES;
    // After our lease clears the base, the saved color is the evidence.
    C27OptionColorLease *lease=objc_getAssociatedObject(v,&c27OptionColorKey);
    return lease.saved && [v.backgroundColor isEqual:UIColor.clearColor];
}
static BOOL C27OptionSliderEvidence(UIView *root,UIView *exclude,CGFloat hostWidth,
                                    BOOL *knownSlider) {
    NSMutableArray<UIView *> *todo=[NSMutableArray arrayWithArray:root.subviews];
    NSUInteger budget=96;
    BOOL evidence=NO;
    while (todo.count && budget--) {
        UIView *v=todo.lastObject; [todo removeLastObject];
        if (v==exclude || [v isKindOfClass:C27GlassView.class]) continue;
        if (C27GlassSliderView(v) || C27GlassIs(v,"MRUContinuousSliderView")) {
            *knownSlider=YES; return NO;
        }
        if ([v isKindOfClass:UILabel.class]) {
            NSString *text=((UILabel *)v).text;
            if ([text containsString:@"%"]) evidence=YES;
            continue;
        }
        CGFloat r,g,b,a;
        UIColor *color=[v.backgroundColor resolvedColorWithTraitCollection:v.traitCollection];
        if (!evidence && v.bounds.size.width>=hostWidth*0.75 &&
            v.bounds.size.height>=24 &&
            [color getRed:&r green:&g blue:&b alpha:&a] && a>0.5 &&
            MIN(MIN(r,g),b)>=0.75) evidence=YES;
        NSArray<UIView *> *subs=v.subviews;
        if (subs.count) [todo addObjectsFromArray:subs];
    }
    return evidence && !*knownSlider;
}
static BOOL C27OptionExpandedSlider(UIView *v) {
    if (!C27GlassFiniteRect(v.bounds) || !isfinite(v.layer.cornerRadius) ||
        C27GlassSliderView(v) || C27GlassIs(v,"MRUContinuousSliderView") ||
        [v isKindOfClass:C27GlassView.class] || [v isKindOfClass:UILabel.class] ||
        [v isKindOfClass:UIImageView.class]) return NO;
    CGFloat w=v.bounds.size.width,h=v.bounds.size.height;
    if (w<52 || w>176 || h<110 || h<=w*1.35) return NO;
    if (v.layer.cornerRadius<w*0.14 && !v.clipsToBounds && !v.layer.masksToBounds) return NO;
    if (!C27GlassIsMaterial(v) && !C27OptionSolidBase(v)) return NO;
    BOOL known=NO;
    if (C27OptionSliderEvidence(v,nil,w,&known)) return YES;
    if (known) return NO;
    UIView *parent=v.superview;
    if (!parent || C27GlassSliderView(parent) ||
        C27GlassIs(parent,"MRUContinuousSliderView")) return NO;
    CGFloat pw=parent.bounds.size.width,ph=parent.bounds.size.height;
    if (!C27GlassFiniteRect(parent.bounds) || w<pw*0.88 || h<ph*0.88) return NO;
    return C27OptionSliderEvidence(parent,v,w,&known);
}
static BOOL C27OptionInsideHearing(UIView *v) {
    for (UIView *p=v;p;p=p.superview) {
        if (C27GlassIs(p,"HACCStackView") || C27GlassIs(p,"HACCStatusView")) return YES;
        id next=p.nextResponder;
        if (C27GlassIs(next,"HACCShortcutViewController") || C27GlassIs(next,"HACCContentViewController")) return YES;
    }
    return NO;
}
static BOOL C27OptionRootAttached(UIView *root,UIView *owner) {
    if (!root || !owner) return NO;
    if ([root isDescendantOfView:owner]) return YES;
    UIView *shellRoot=C27GlassIvar(C27FiveLiveShell(),"_root");
    return shellRoot && [root isDescendantOfView:shellRoot] && !root.hidden && root.alpha>0.01;
}
static BOOL C27OptionAvailable(UIView *v,UIView *root,UIView *scope) {
    if (!root || !scope || ![v isDescendantOfView:root] ||
        !C27GlassVisibleInModule(root,scope) || !C27GlassVisibleInModule(v,scope)) return NO;
    for (UIView *p=v;p;p=p.superview) {
        if (p.hidden || p.alpha<=0.01 || ([p isKindOfClass:UIControl.class] && ((UIControl *)p).selected)) return NO;
        if (p==scope) return YES;
    }
    return NO;
}
static BOOL C27OptionEligible(C27OptionColorLease *lease) {
    UIView *v=lease.surface;
    BOOL isRound=C27OptionRound(v);
    BOOL expanded=!isRound && C27OptionExpandedSlider(v);
    BOOL isCapsule=!isRound && (expanded || C27OptionCapsuleSlider(v));
    if (!lease.owner || !C27OptionRootAttached(lease.root,lease.owner) ||
        !C27OptionAvailable(v,lease.root,lease.scope) ||
        (!isRound && !isCapsule && !lease.explicitRing) ||
        C27OptionInsideHearing(v)) return NO;
    if (lease.material) {
        C27GlassBinding *b=lease.binding;
        // RingVolume's track material carries a native capsule layer.mask;
        // the explicit path replaces it (restored on detach) instead of
        // being vetoed into a flat dark rail.
        return C27GlassDedicatedMaterial(v) && (!v.layer.mask || lease.explicitRing ||
            (b.ownsMask && v.layer.mask==b.blank));
    }
    // An explicit background child must remain paint-only. A control or
    // custom capsule slider may keep its native glyphs, labels, fill and gestures intact.
    if (![v isKindOfClass:UIControl.class] && !isCapsule && !lease.explicitRing) {
        if ((v.class!=UIView.class && !C27GlassIs(v,"MTMaterialView")) ||
            v.gestureRecognizers.count || v.interactions.count || v.isAccessibilityElement) return NO;
        for (UIView *child in v.subviews) {
            if (child==lease.binding.glass) continue;
            if (![child isKindOfClass:UIImageView.class]) return NO;
        }
    }
    BOOL owned=lease.saved && [v.backgroundColor isEqual:UIColor.clearColor];
    // An expanded slider's track may be light gray rather than dark; its
    // structural match is strong enough to lease (and restore) that color.
    return (C27SliderDarkBase(v) || owned || expanded || lease.explicitRing) &&
        (!v.layer.mask || lease.explicitRing) &&
        !v.layer.contents && !v.layer.filters.count && !v.layer.compositingFilter;
}
static void C27OptionRelease(C27OptionColorLease *lease) {
    if (!lease) return;
    [lease restore];
    C27GlassBinding *b=lease.binding;
    // A native/generic/slider binding may have replaced ours since last visit.
    if (b && objc_getAssociatedObject(lease.surface,&bindingKey)==b &&
        objc_getAssociatedObject(b,&c27OptionColorKey)==lease) C27GlassDetach(b);
    if (lease.surface && objc_getAssociatedObject(lease.surface,&c27OptionColorKey)==lease)
        objc_setAssociatedObject(lease.surface,&c27OptionColorKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
// The owner may disappear while native controllers/views survive elsewhere.
// Weak anchors avoid retaining native UI; destruction releases only orphaned leases.
@interface C27OptionRegistry : NSObject
@property(nonatomic,strong) NSHashTable<UIView *> *anchors;
@end
@implementation C27OptionRegistry
- (void)dealloc {
    for (UIView *v in _anchors.allObjects) {
        C27OptionColorLease *lease=objc_getAssociatedObject(v,&c27OptionColorKey);
        if (!lease.owner) C27OptionRelease(lease);
    }
}
@end
static void C27OptionPlate(UIView *v,UIView *owner,UIView *root,UIView *scope,BOOL material,
                           BOOL explicitRing,
                           NSMutableSet<UIView *> *seen,NSMutableSet<UIView *> *current) {
    C27OptionColorLease *lease=objc_getAssociatedObject(v,&c27OptionColorKey);
    C27GlassBinding *old=objc_getAssociatedObject(v,&bindingKey);
    // Never take over another visitor's binding or overwrite its callbacks.
    if (old && (!lease || lease.binding!=old ||
        objc_getAssociatedObject(old,&c27OptionColorKey)!=lease)) {
        C27OptionRelease(lease); return;
    }
    if (!lease) { lease=[C27OptionColorLease new]; lease.surface=v; }
    lease.owner=owner; lease.root=root; lease.scope=scope; lease.material=material;
    lease.explicitRing=lease.explicitRing || explicitRing;
    if (!C27OptionEligible(lease)) {
        C27OptionRelease(lease);
        // The generic walker must not immediately re-mask a selected material.
        if (material) [seen addObject:v];
        return;
    }
    // Capsule sliders get the full pill radius (short side / 2, same rule as
    // C27PillSliderCapsuleRadius), not their squarer native corner: matching
    // the fill's capsule contour is what removes the offset crescent rim at
    // the top/bottom edges of the brightness side rails.
    CGFloat radius=v.layer.cornerRadius;
    if (lease.explicitRing || C27OptionRound(v) || C27OptionCapsuleSlider(v) ||
        C27OptionExpandedSlider(v))
        radius=MIN(v.bounds.size.width,v.bounds.size.height)*0.5;
    if (lease.explicitRing) C27GlassAllowReplaceNativeMask(v);
    C27GlassBind(v,scope,material,!material,radius,seen);
    C27GlassBinding *b=objc_getAssociatedObject(v,&bindingKey);
    if (!b || ![seen containsObject:v]) { C27OptionRelease(lease); return; }
    lease.binding=b;
    objc_setAssociatedObject(v,&c27OptionColorKey,lease,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [current addObject:v];
    // Install once per binding, not once per refresh. The lease holds only weak
    // references to views/binding, so dismiss/deallocation cannot form a cycle.
    if (!objc_getAssociatedObject(b,&c27OptionColorKey)) {
        objc_setAssociatedObject(b,&c27OptionColorKey,lease,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        b.restoreOwnedAppearance=^{ [lease restore]; };
        void (^previous)(C27GlassView *)=b.glass.readinessChanged;
        b.glass.readinessChanged=^(C27GlassView *g) {
            // Async readiness is another mutation point: selection, ownership,
            // controller attachment and geometry must be checked again first.
            if (objc_getAssociatedObject(lease.surface,&bindingKey)!=lease.binding ||
                !C27OptionEligible(lease)) { C27OptionRelease(lease); return; }
            if (previous) previous(g);
            if (!g.ready) [lease restore];
            else if (!lease.material && (C27SliderDarkBase(lease.surface) ||
                     lease.explicitRing ||
                     C27OptionExpandedSlider(lease.surface))) {
                lease.saved=lease.surface.backgroundColor;
                lease.surface.backgroundColor=UIColor.clearColor;
            }
        };
    }
    if (!material) {
        if (b.glass.ready && (C27SliderDarkBase(v) || lease.explicitRing ||
                              C27OptionExpandedSlider(v))) {
            lease.saved=v.backgroundColor; v.backgroundColor=UIColor.clearColor;
        }
        if (v.subviews.firstObject!=b.glass) [v sendSubviewToBack:b.glass];
    }
}
// RingVolume re-applies its own squarer continuous corner (52.5pt on Pro
// Max) in every layoutSubviews, and dragging relayouts every frame. Our
// refresh-time forcing of the full capsule therefore fought it frame by
// frame: the body clip oscillated between the two contours and the glass
// rim showed as an offset ghost at the top/bottom while sliding. Re-assert
// the capsule contour and the glass geometry in the same layout pass,
// after the original layout, so they can never be a frame apart.
static IMP c27RingLayoutOriginal;
static BOOL c27RingHookInstalled;
static void C27RingSyncAfterLayout(UIView *v) {
    CGFloat rw=v.bounds.size.width,rh=v.bounds.size.height;
    if (rw<36 || rh<=rw*1.15) return;
    C27GlassBinding *binding=nil;
    for (UIView *child in v.subviews) {
        C27GlassBinding *b=objc_getAssociatedObject(child,&bindingKey);
        if (b && b.glass.superview==v) { binding=b; break; }
    }
    if (!binding) return; // no live plate: leave the rail exactly as shipped
    CGFloat pill=MIN(rw,rh)*0.5;
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    v.layer.cornerCurve=kCACornerCurveCircular;
    if (fabs(v.layer.cornerRadius-pill)>0.01) v.layer.cornerRadius=pill;
    v.layer.masksToBounds=YES;
    UIView *anchor=binding.anchor;
    if (anchor && anchor.superview==v) {
        C27GlassView *glass=binding.glass;
        if (!CGAffineTransformEqualToTransform(glass.transform,CGAffineTransformIdentity))
            glass.transform=CGAffineTransformIdentity;
        if (!CGRectEqualToRect(glass.frame,anchor.frame)) glass.frame=anchor.frame;
        if (glass.glassContinuousCorners) glass.glassContinuousCorners=NO;
        if (fabs(glass.glassCornerRadius-pill)>0.01) glass.glassCornerRadius=pill;
    }
    [CATransaction commit];
}
static void C27RingLayoutSubviews(UIView *v,SEL cmd) {
    if (c27RingLayoutOriginal) ((void(*)(id,SEL))c27RingLayoutOriginal)(v,cmd);
    if (NSThread.isMainThread) C27RingSyncAfterLayout(v);
}
static void C27GlassInstallRingVolumeHook(void) {
    if (c27RingHookInstalled) return;
    Class cls=objc_getClass("RingVolumeRingerSliderView");
    SEL sel=@selector(layoutSubviews);
    if (!cls || !C27HookCanInstall(cls,sel,"v",@[])) return;
    Class sup=class_getSuperclass(cls);
    if (sup && class_getInstanceMethod(cls,sel)==class_getInstanceMethod(sup,sel)) return;
    c27RingHookInstalled=YES;
    MSHookMessageEx(cls,sel,(IMP)C27RingLayoutSubviews,&c27RingLayoutOriginal);
}
static void C27GlassWalkOptions(UIView *root,UIView *owner,UIView *scope,NSMutableSet<UIView *> *seen,
                                NSMutableSet<UIView *> *current) {
    if (!C27GlassVisibleInModule(root,scope)) return;
    NSMutableArray<UIView *> *todo=[NSMutableArray arrayWithObject:root];
    NSUInteger budget=1024;
    while (todo.count && budget--) {
        UIView *v=todo.lastObject;[todo removeLastObject];
        if (!C27GlassVisibleInModule(v,scope) || [v isKindOfClass:C27GlassView.class] ||
            [v isKindOfClass:UILabel.class] || [v isKindOfClass:UIImageView.class]) continue;
        if (C27GlassSliderView(v) || C27GlassIs(v,"MRUContinuousSliderView")) {
            C27SliderTrack(v,scope,seen); continue; // never walk fill/glyphs
        }
        if (C27GlassIs(v,"RingVolumeRingerSliderView")) {
            // Deterministic third-party rail: structural recognition kept
            // missing it (native capsule mask on its dark material vetoed
            // the plate). Anchor its full-size material child directly,
            // force the full-capsule contour so fill+glass clip like the
            // system rail, and never descend into its fill/label.
            CGFloat rw=v.bounds.size.width,rh=v.bounds.size.height;
            C27GlassInstallRingVolumeHook();
            if (rw>=36 && rh>rw*1.15) {
                CGFloat pill=MIN(rw,rh)*0.5;
                // Write the rail's own cornerRadius property too: its
                // layoutSubviews reapplies that value (continuous curve)
                // every drag frame, so layer-only forcing oscillates.
                SEL setRadius=sel_registerName("setCornerRadius:");
                if (C27HookCanInstall(object_getClass(v),setRadius,"v",@[@"d"]))
                    ((void(*)(id,SEL,CGFloat))objc_msgSend)(v,setRadius,pill);
                v.layer.cornerCurve=kCACornerCurveCircular;
                v.layer.cornerRadius=MIN(rw,rh)*0.5;
                v.layer.masksToBounds=YES;
            }
            UIView *track=nil;
            for (UIView *child in v.subviews) {
                if (C27GlassIsMaterial(child) &&
                    child.bounds.size.width>=rw*0.88 &&
                    child.bounds.size.height>=rh*0.88) { track=child; break; }
            }
            if (track) C27OptionPlate(track,owner,root,scope,YES,YES,seen,current);
            else C27OptionPlate(v,owner,root,scope,NO,YES,seen,current);
            continue;
        }
        C27OptionColorLease *lease=objc_getAssociatedObject(v,&c27OptionColorKey);
        if (C27GlassIsMaterial(v)) {
            if (lease || C27OptionRound(v) || C27OptionCapsuleSlider(v) ||
                C27OptionExpandedSlider(v)) {
                C27OptionPlate(v,owner,root,scope,YES,NO,seen,current);
                if ([current containsObject:v]) continue;
            }
        } else if (C27OptionExpandedSlider(v) ||
                   (C27OptionCapsuleSlider(v) &&
                    (C27SliderDarkBase(v) || (lease && lease.saved)))) {
            C27OptionPlate(v,owner,root,scope,NO,NO,seen,current);
            if ([current containsObject:v]) continue;
        } else if ([v isKindOfClass:UIControl.class]) {
            C27OptionPlate(v,owner,root,scope,NO,NO,seen,current);
            if ([current containsObject:v]) continue;
            const char *bgNames[]={
                "_backgroundView", "_normalStateBackgroundView",
                "_normalBackground", "_backgroundMaterialView"
            };
            SEL bgSels[]={
                sel_registerName("backgroundView"),
                sel_registerName("normalStateBackgroundView")
            };
            BOOL boundChild=NO;
            for (NSUInteger i=0;i<2 && !boundChild;i++) {
                id bg=C27FiveObject(v,bgSels[i]);
                if ([bg isKindOfClass:UIView.class] && [bg isDescendantOfView:v]) {
                    C27OptionPlate(bg,owner,root,scope,C27GlassIsMaterial(bg),NO,seen,current);
                    boundChild=[current containsObject:bg];
                }
            }
            for (NSUInteger i=0;i<4 && !boundChild;i++) {
                id bg=C27GlassIvar(v,bgNames[i]);
                if ([bg isKindOfClass:UIView.class] && [bg isDescendantOfView:v]) {
                    C27OptionPlate(bg,owner,root,scope,C27GlassIsMaterial(bg),NO,seen,current);
                    boundChild=[current containsObject:bg];
                }
            }
            if (boundChild) continue;
        }
        NSArray<UIView *> *subs=v.subviews;
        if (subs.count) for (UIView *child in [subs copy]) [todo addObject:child];
    }
}
static void C27GlassVisitBrightnessOptions(UIView *owner,UIView *scope,NSMutableSet<UIView *> *seen) {
    if (!C27GlassIs(owner,"C27BrightnessView") && !C27GlassIs(owner,"C27VolumeView") &&
        !C27GlassIs(owner,"C27ButtonModuleView")) return;
    C27OptionRegistry *registry=objc_getAssociatedObject(owner,&c27OptionRegistryKey);
    NSHashTable<UIView *> *previous=registry.anchors;
    // viewIfLoaded must not create controllers, trigger privacy prompts or start recording.
    // _C27SetSliderBackgroundShown attaches _holder / _background.view directly under
    // shellRoot (owner.superview.superview) while expanded, so accept both owner and shellRoot.
    UIView *shellRoot=C27GlassIvar(C27FiveLiveShell(),"_root");
    const char *names[]={"_background","_vc"};
    UIView *loadedContents[2]={nil,nil};
    for (NSUInteger i=0;i<2;i++) {
        UIViewController *vc=C27GlassIvar(owner,names[i]);
        if (![vc isKindOfClass:UIViewController.class]) continue;
        UIView *content=vc.viewIfLoaded;
        if (content && ([content isDescendantOfView:owner] ||
            (shellRoot && [content isDescendantOfView:shellRoot] && !content.hidden && content.alpha>0.01)))
            loadedContents[i]=content;
    }
    UIView *holder=C27GlassIvar(owner,"_holder");
    BOOL hasHolder=C27GlassIs(holder,"C27BackgroundHolder") &&
        ([holder isDescendantOfView:owner] ||
         (shellRoot && [holder isDescendantOfView:shellRoot] && !holder.hidden && holder.alpha>0.01));
    // Brightness/volume also host direct sibling sliders outside the loaded
    // controllers: brightness auxiliaries and third-party rails injected
    // beside the volume slider. Walk them into the same registry/current set
    // so a plate is never released by one channel and rebound by another.
    BOOL directSliders=C27GlassIs(owner,"C27BrightnessView") ||
        C27GlassIs(owner,"C27VolumeView");
    if (!previous.count && !loadedContents[0] && !loadedContents[1] && !hasHolder &&
        !directSliders) return;
    NSMutableSet<UIView *> *current=[NSMutableSet set];
    for (NSUInteger i=0;i<2;i++) {
        UIView *content=loadedContents[i];
        if (!content) continue;
        UIView *effScope=[content isDescendantOfView:scope] ? scope : content;
        C27GlassWalkOptions(content,owner,effScope,seen,current);
    }
    if (hasHolder) {
        UIView *effScope=[holder isDescendantOfView:scope] ? scope : holder;
        C27GlassWalkOptions(holder,owner,effScope,seen,current);
    }
    if (directSliders) {
        UIView *primary=C27GlassIs(owner,"C27BrightnessView") ?
            C27GlassIvar(owner,"_slider") : nil;
        for (UIView *sub in [owner.subviews copy]) {
            if (sub==primary || [sub isKindOfClass:C27GlassView.class]) continue;
            UIView *effScope=[sub isDescendantOfView:scope] ? scope : sub;
            C27GlassWalkOptions(sub,owner,effScope,seen,current);
        }
    }
    // The host intentionally retains unseen attached bindings during reparenting.
    // Reconcile OUR previous local anchors explicitly, including replaced/unloaded
    // controllers, removed background children and budget/pruning exclusions.
    for (UIView *v in previous.allObjects) if (![current containsObject:v]) {
        C27OptionColorLease *lease=objc_getAssociatedObject(v,&c27OptionColorKey);
        if (!lease || lease.owner!=owner) continue;
        BOOL material=lease.material;
        C27OptionRelease(lease);
        if (material) [seen addObject:v];
    }
    if (!registry) {
        registry=[C27OptionRegistry new];
        objc_setAssociatedObject(owner,&c27OptionRegistryKey,registry,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    registry.anchors=[NSHashTable weakObjectsHashTable];
    for (UIView *v in current) [registry.anchors addObject:v];
}
