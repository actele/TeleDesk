#import <CoreVideo/CoreVideo.h>
#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, TeleDeskSignalState) {
  TeleDeskSignalStateConnecting = 0,
  TeleDeskSignalStateConnected,
  TeleDeskSignalStateFailed,
  TeleDeskSignalStateClosed,
  TeleDeskSignalStateReconnecting,
  TeleDeskSignalStateServerClosed,
  TeleDeskSignalStateTLSCertificateError,
  TeleDeskSignalStateCredentialUnavailable,
  TeleDeskSignalStateServerRestarting,
};

typedef NS_ENUM(NSInteger, TeleDeskConnectionState) {
  TeleDeskConnectionStateConnecting = 0,
  TeleDeskConnectionStateConnected,
  TeleDeskConnectionStateGathering,
  TeleDeskConnectionStateDisconnected,
  TeleDeskConnectionStateFailed,
  TeleDeskConnectionStateClosed,
  TeleDeskConnectionStateIncorrectPassword,
  TeleDeskConnectionStateNoSuchID,
  TeleDeskConnectionStateRemoteUnavailable,
  TeleDeskConnectionStateProxyRelayUnavailable,
};

typedef NS_ENUM(NSInteger, TeleDeskPointerAction) {
  TeleDeskPointerActionMove = 0,
  TeleDeskPointerActionLeftDown,
  TeleDeskPointerActionLeftUp,
  TeleDeskPointerActionRightDown,
  TeleDeskPointerActionRightUp,
  TeleDeskPointerActionMiddleDown,
  TeleDeskPointerActionMiddleUp,
};

typedef NS_ENUM(NSInteger, TeleDeskVideoAdaptationPolicy) {
  TeleDeskVideoAdaptationPolicyFrameRatePriority = 0,
  TeleDeskVideoAdaptationPolicyQualityPriority,
  TeleDeskVideoAdaptationPolicyBalanced,
};

@class TeleDeskRTCBridge;
@class UIImage;

typedef NS_ENUM(NSInteger, TeleDeskTraversalMode) {
  TeleDeskTraversalModeUnknown = 0,
  TeleDeskTraversalModeDirect,
  TeleDeskTraversalModeRelay,
};

typedef struct {
  uint32_t inboundBitrate;
  uint32_t outboundBitrate;
  float lossRate;
} TeleDeskTrafficStats;

/// Value snapshot: no MiniRTC callback-owned memory crosses the main queue.
typedef struct {
  TeleDeskTrafficStats video;
  TeleDeskTrafficStats audio;
  TeleDeskTrafficStats data;
  TeleDeskTrafficStats total;
  double rttMilliseconds;
  BOOL srtpActive;
  TeleDeskTraversalMode traversalMode;
  char relayProtocol[8];
} TeleDeskNetworkStats;

@protocol TeleDeskRTCBridgeDelegate <NSObject>
@optional
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didChangeSignalState:(TeleDeskSignalState)state;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didChangeIdentityStorageError:(BOOL)hasError;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    joinDelivery:(NSString *)status remoteID:(NSString *)remoteID;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didChangeConnectionState:(TeleDeskConnectionState)state
                    remoteID:(NSString *)remoteID
                      detail:(NSString *)detail
    NS_SWIFT_NAME(rtcBridge(_:didChange:remoteID:detail:));
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didProvisionIdentity:(NSString *)identity;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceivePixelBuffer:(CVPixelBufferRef)pixelBuffer
                    width:(NSInteger)width
                   height:(NSInteger)height
            captureUptime:(NSTimeInterval)captureUptime;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveHostName:(NSString *)hostName
            appVersion:(NSString *)appVersion
              platform:(NSString *)platform
          displayNames:(NSArray<NSString *> *)displayNames
          displaySizes:(NSArray<NSValue *> *)displaySizes
 supportsVideoSettings:(BOOL)supportsVideoSettings
 supportsHighFrameRate:(BOOL)supportsHighFrameRate
     supportsTextInput:(BOOL)supportsTextInput
 supportsRelativeMouse:(BOOL)supportsRelativeMouse
   supportsNativeTouch:(BOOL)supportsNativeTouch
     supportsNativePen:(BOOL)supportsNativePen
    supportsMicrophone:(BOOL)supportsMicrophone
      lockOnDisconnect:(nullable NSNumber *)lockOnDisconnect
 otherControllersConnected:(BOOL)otherControllersConnected;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge disconnectLockResult:(uint32_t)requestID accepted:(BOOL)accepted;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge microphoneRequest:(uint32_t)request
          sharing:(BOOL)sharing error:(NSString *)error;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveVideoSettingsQuality:(NSInteger)quality
                        frameRate:(NSInteger)frameRate
                       preference:(NSInteger)preference
                        requestID:(uint32_t)requestID
                         accepted:(BOOL)accepted;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceivePresence:(NSDictionary<NSString *, NSNumber *> *)presence
               snapshot:(BOOL)snapshot;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveDisplayResolutions:(NSData *)message;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didFailDisplayResolutionRequest:(uint32_t)requestID;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveAnnouncementMessage:(NSData *)message;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didFailAnnouncementRequest:(NSString *)requestID;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
      didReceiveCursorShape:(NSInteger)shape
                     bitmap:(nullable UIImage *)bitmap
                    hotspot:(CGPoint)hotspot
             positionUpdate:(BOOL)positionUpdate
              positionValid:(BOOL)positionValid
                          x:(float)x
                          y:(float)y
              visualOffsetX:(float)visualOffsetX
              visualOffsetY:(float)visualOffsetY
               displayIndex:(NSInteger)displayIndex;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveClipboardText:(NSString *)text;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveServiceAvailable:(BOOL)available
              interactiveStage:(NSString *)stage;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didSendSecureAttention:(BOOL)success;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceivePrivacyStatus:(NSData *)data;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didSendPrivacyRequest:(uint32_t)requestID success:(BOOL)success;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didUpdateFileTransfer:(NSString *)fileName
                 progress:(double)progress
                  sending:(BOOL)sending;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didReceiveFileAtURL:(NSURL *)fileURL;
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didUpdateNetworkStats:(TeleDeskNetworkStats)stats
             localDecoder:(NSString *)decoder
            localEndpoint:(NSString *)localEndpoint
           remoteEndpoint:(NSString *)remoteEndpoint
    NS_SWIFT_NAME(rtcBridge(_:didUpdateNetworkStats:localDecoder:localEndpoint:remoteEndpoint:));
- (void)rtcBridge:(TeleDeskRTCBridge *)bridge
    didUpdateRemoteVideoEncoder:(NSString *)encoder captureMethod:(NSString *)captureMethod;
@end

/// Objective-C++ boundary around the native MiniRTC C API.
///
/// All MiniRTC ownership and calls are serialized internally. Delegate methods
/// are delivered on the main queue so SwiftUI never touches callback threads.
@interface TeleDeskRTCBridge : NSObject
- (instancetype)init NS_UNAVAILABLE;
/// Delivers owned PCM on the player's serial queue, independently of UI delegates.
- (instancetype)initWithAudioQueue:(dispatch_queue_t)queue
                      audioHandler:(void (^)(NSData *pcm, NSTimeInterval receivedAt))handler;
@property(nonatomic) BOOL viewOnly;
+ (NSString *)gameLayout:(NSString *)request NS_SWIFT_NAME(gameLayout(_:));
+ (NSString *)diagnosticReport:(NSString *)host port:(NSInteger)port lastFailure:(BOOL)failure
    NS_SWIFT_NAME(diagnosticReport(_:port:lastFailure:));
+ (NSString *)historyEndpoint:(NSString *)host port:(NSInteger)port NS_SWIFT_NAME(historyEndpoint(_:port:));
+ (BOOL)isDomainEndpoint:(NSString *)input NS_SWIFT_NAME(isDomainEndpoint(_:));
+ (nullable NSString *)normalizedProxy:(NSString *)input full:(BOOL)full NS_SWIFT_NAME(normalizedProxy(_:full:));
+ (nullable NSString *)directEndpoint:(NSString *)input NS_SWIFT_NAME(directEndpoint(_:));
+ (nullable NSDictionary<NSString *, NSString *> *)deviceTrustInfoForDeviceID:(NSString *)deviceID;

@property(nonatomic, weak, nullable) id<TeleDeskRTCBridgeDelegate> delegate;

// Uses the same release/patch ordering as the desktop controller.
+ (nullable NSString *)availableUpdateForAppVersion:(NSString *)appVersion
                                       releaseJSON:(NSData *)releaseJSON
    NS_SWIFT_NAME(availableUpdate(appVersion:releaseJSON:));

- (void)configureWithSignalHost:(NSString *)host
                     signalPort:(NSInteger)signalPort
                          proxy:(NSString *)proxy full:(BOOL)full;
- (void)setVideoAdaptationPolicy:(TeleDeskVideoAdaptationPolicy)policy;
- (void)sendVideoSettingsWithQuality:(NSInteger)quality
                          frameRate:(NSInteger)frameRate
                         preference:(NSInteger)preference
                          requestID:(uint32_t)requestID
    NS_SWIFT_NAME(sendVideoSettings(quality:frameRate:preference:requestID:));
- (void)requestDisconnectLock:(uint32_t)requestID;
- (void)sendDisplayResolution:(NSInteger)displayID
                  displayKey:(NSString *)displayKey
                       width:(NSInteger)width
                      height:(NSInteger)height
                   requestID:(uint32_t)requestID
    NS_SWIFT_NAME(sendDisplayResolution(displayID:displayKey:width:height:requestID:));
- (void)requestPresenceForRemoteIDs:(NSArray<NSString *> *)remoteIDs
                         subscribe:(BOOL)subscribe
    NS_SWIFT_NAME(requestPresence(remoteIDs:subscribe:));
- (void)invalidatePresence;
- (void)sendAnnouncementRequest:(NSData *)request requestID:(NSString *)requestID
    NS_SWIFT_NAME(sendAnnouncementRequest(_:requestID:));

- (void)connectToRemoteID:(NSString *)remoteID
                 password:(NSString *)password
              expectedKey:(NSString *)expectedKey
                    saved:(BOOL)saved
               forceRelay:(BOOL)forceRelay
       displayResolutions:(NSData *)displayResolutions;
- (void)disconnect;
- (void)verifySignalingAfterBackground:(BOOL)afterBackground
    NS_SWIFT_NAME(verifySignaling(afterBackground:));
// Close both session and signaling peers, including automatic reconnection.
- (void)stopNetworking;
- (void)requestKeyFrame;

- (void)gameControl:(NSInteger)control x:(float)x y:(float)y binding:(NSInteger)binding
           pointerX:(float)pointerX pointerY:(float)pointerY
    NS_SWIFT_NAME(gameControl(_:x:y:binding:pointerX:pointerY:));
- (void)sendTouchContacts:(NSArray<NSArray<NSNumber *> *> *)contacts display:(NSInteger)display
    NS_SWIFT_NAME(sendTouch(contacts:display:));
- (void)sendPointerAtX:(float)x
                     y:(float)y
                action:(TeleDeskPointerAction)action
    NS_SWIFT_NAME(sendPointer(x:y:action:));
- (void)sendScrollX:(float)x y:(float)y deltaX:(NSInteger)deltaX
              deltaY:(NSInteger)deltaY;
- (void)sendWindowsKeyCode:(NSUInteger)keyCode isDown:(BOOL)isDown;
- (void)sendKeyChord:(NSUInteger)keyCode modifiers:(NSArray<NSNumber *> *)modifiers;
- (void)sendText:(NSString *)text;
- (void)sendCommittedText:(NSString *)text;
- (void)switchToDisplay:(NSInteger)displayIndex;
+ (BOOL)activatePlaybackAudio;
- (void)setMicrophoneRequest:(uint32_t)request windows:(BOOL)windows;
- (void)setAudioEnabled:(BOOL)enabled;
- (void)sendClipboardText:(NSString *)text;
- (void)sendFileAtURL:(NSURL *)fileURL;
- (void)sendSecureAttentionSequence;
- (void)sendPrivacyCommand:(BOOL)enable
                      lock:(BOOL)lock
           blockLocalInput:(BOOL)blockLocalInput
                 requestID:(uint32_t)requestID;

@end

NS_ASSUME_NONNULL_END
