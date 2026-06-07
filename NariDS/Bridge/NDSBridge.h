#pragma once
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
#import <AVFoundation/AVFoundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSUInteger, NDSButton) {
    NDSButtonA      = 1 << 0,
    NDSButtonB      = 1 << 1,
    NDSButtonSelect = 1 << 2,
    NDSButtonStart  = 1 << 3,
    NDSButtonRight  = 1 << 4,
    NDSButtonLeft   = 1 << 5,
    NDSButtonUp     = 1 << 6,
    NDSButtonDown   = 1 << 7,
    NDSButtonR      = 1 << 8,
    NDSButtonL      = 1 << 9,
    NDSButtonX      = 1 << 10,
    NDSButtonY      = 1 << 11,
};

typedef void (^NDSFrameCallback)(const uint32_t* _Nonnull topScreen,
                                  const uint32_t* _Nonnull bottomScreen);
typedef void (^NDSAudioCallback)(const int16_t* _Nonnull samples, int count);

@interface NDSEmulator : NSObject

@property (nonatomic, assign) BOOL running;
@property (nonatomic, assign) float speedMultiplier;
@property (nonatomic, assign) BOOL soundEnabled;

- (instancetype)init;
- (BOOL)loadROM:(NSData *)romData;
- (void)reset;
- (void)runFrame;
- (void)startEmulation;
- (void)pauseEmulation;
- (void)stopEmulation;

- (void)pressButton:(NDSButton)button;
- (void)releaseButton:(NDSButton)button;
- (void)touchAtX:(uint16_t)x y:(uint16_t)y;
- (void)releaseTouchScreen;

- (void)setFrameCallback:(NDSFrameCallback)callback;
- (void)setAudioCallback:(NDSAudioCallback)callback;

- (NSData * _Nullable)saveStateToData;
- (BOOL)loadStateFromData:(NSData *)data;

- (void)addCheatWithName:(NSString *)name codes:(NSArray<NSNumber *> *)codes;
- (void)enableCheat:(NSString *)name enabled:(BOOL)enabled;
- (void)clearCheats;

// Screen dimensions
@property (nonatomic, readonly) NSInteger screenWidth;
@property (nonatomic, readonly) NSInteger screenHeight;

@end

NS_ASSUME_NONNULL_END
