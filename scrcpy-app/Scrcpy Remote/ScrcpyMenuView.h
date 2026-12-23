#import <UIKit/UIKit.h>
#import <SDL3/SDL.h>

NS_ASSUME_NONNULL_BEGIN

// 设备类型枚举
typedef NS_ENUM(NSInteger, ScrcpyDeviceType) {
    ScrcpyDeviceTypeADB = 0
};

@protocol ScrcpyMenuViewDelegate <NSObject>

@optional
// 原有的代理方法
- (void)didTapBackButton;
- (void)didTapHomeButton;
- (void)didTapSwitchButton;
- (void)didTapKeyboardButton;
- (void)didTapActionsButton;
- (void)didTapDisconnectButton;

@end

@interface ScrcpyMenuView : UIView <UIGestureRecognizerDelegate, UITableViewDataSource, UITableViewDelegate, UIDocumentPickerDelegate>

@property (nonatomic, weak) id<ScrcpyMenuViewDelegate> delegate;

- (instancetype)initWithFrame:(CGRect)frame;
- (void)addToActiveWindow;
- (void)updateLayout;

// 新增：配置设备类型相关的按钮显示
- (void)configureForDeviceType:(ScrcpyDeviceType)deviceType;

// 新增：从字符串创建设备类型的便利方法
+ (ScrcpyDeviceType)deviceTypeFromString:(NSString *)deviceTypeString;

@end

NS_ASSUME_NONNULL_END 
