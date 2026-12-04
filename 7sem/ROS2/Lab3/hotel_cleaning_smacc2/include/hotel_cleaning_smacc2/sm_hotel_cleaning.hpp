#pragma once

#include <chrono>
#include <smacc2/smacc.hpp>

#include <cl_keyboard/cl_keyboard.hpp>
#include <cl_keyboard/client_behaviors/cb_default_keyboard_behavior.hpp>

#include <cl_ros2_timer/cl_ros2_timer.hpp>
#include <cl_ros2_timer/client_behaviors/cb_timer_countdown_once.hpp>

#include <sr_event_countdown/sr_event_countdown.hpp>

using namespace boost;
using namespace smacc2;
using namespace smacc2::state_reactors;
using namespace smacc2::default_events;
using namespace smacc2::default_transition_tags;
using namespace cl_ros2_timer;
using namespace cl_keyboard;
using namespace std::chrono_literals;

namespace hotel_cleaning_smacc2
{

class OrTimer : public smacc2::Orthogonal<OrTimer>
{
public:
  void onInitialize() override
  {
    this->createClient<ClRos2Timer>();
  }
};

class OrKeyboard : public smacc2::Orthogonal<OrKeyboard>
{
public:
  void onInitialize() override
  {
    this->createClient<ClKeyboard>();
  }
};

struct StCheckSupplies;
struct SsCleanBed;
struct StIdle;
struct StAttempting;
struct StReplaceLinen;
struct StSelectDuvet;
struct StCleaningComplete;
struct StCleaningFailed;

struct SmHotelCleaning :
  public smacc2::SmaccStateMachineBase<SmHotelCleaning, StCheckSupplies>
{
  using SmaccStateMachineBase::SmaccStateMachineBase;

  void onInitialize() override
  {
    this->createOrthogonal<OrTimer>();
    this->createOrthogonal<OrKeyboard>();
  }
};

// Superstate: counts failed attempts
struct SsCleanBed :
  smacc2::SmaccState<SsCleanBed, SmHotelCleaning, StIdle>
{
  using SmaccState::SmaccState;

  typedef mpl::list<
    Transition<
      EvCountdownEnd<SrEventCountdown, SsCleanBed>,
      StCleaningFailed
    >,
    Transition<
      EvKeyPressS<cl_keyboard::components::CpKeyboardListener1, OrKeyboard>,
      StReplaceLinen
    >
  > reactions;

  static void staticConfigure()
  {
    static_createStateReactor<
      SrEventCountdown,
      EvCountdownEnd<SrEventCountdown, SsCleanBed>,
      mpl::list<
        EvTimer<CbTimerCountdownOnce, OrTimer>,
        EvKeyPressF<cl_keyboard::components::CpKeyboardListener1, OrKeyboard>
      >
    >(3);
  }

  void onEntry()
  {
    RCLCPP_INFO(getLogger(), "Bed cleaning started. 3 attempts allowed.");
  }
};

// Waiting for an attempt
struct StIdle : smacc2::SmaccState<StIdle, SsCleanBed>
{
  using SmaccState::SmaccState;

  typedef mpl::list<
    Transition<
      EvKeyPressN<cl_keyboard::components::CpKeyboardListener1, OrKeyboard>,
      StAttempting
    >
  > reactions;

  static void staticConfigure()
  {
    configure_orthogonal<OrKeyboard, CbDefaultKeyboardBehavior>();
  }

  void onEntry()
  {
    RCLCPP_INFO(getLogger(), "Press 'n' to start cleaning attempt.");
  }
};

// Cleaning attempt
struct StAttempting : smacc2::SmaccState<StAttempting, SsCleanBed>
{
  using SmaccState::SmaccState;

  typedef mpl::list<
    Transition<
      EvTimer<CbTimerCountdownOnce, OrTimer>,
      StIdle
	  >
  > reactions;

  static void staticConfigure()
  {
    configure_orthogonal<OrTimer, CbTimerCountdownOnce>(10s);
    configure_orthogonal<OrKeyboard, CbDefaultKeyboardBehavior>();
  }

  void onEntry()
  {
    RCLCPP_INFO(
      getLogger(),
      "Cleaning attempt running. Press 'f' to fail, 's' to succeed. Timeout: 10s.");
  }
};

// Check supplies
struct StCheckSupplies :
  smacc2::SmaccState<StCheckSupplies, SmHotelCleaning>
{
  using SmaccState::SmaccState;

  typedef mpl::list<
    Transition<
      EvTimer<CbTimerCountdownOnce, OrTimer>,
      SsCleanBed,
      SUCCESS
    >
  > reactions;

  static void staticConfigure()
  {
    configure_orthogonal<OrTimer, CbTimerCountdownOnce>(2s);
  }

  void onEntry()
  {
    RCLCPP_INFO(getLogger(), "Checking linen and pillows");
  }
};

// Replace linen
struct StReplaceLinen :
  smacc2::SmaccState<StReplaceLinen, SmHotelCleaning>
{
  using SmaccState::SmaccState;

  typedef mpl::list<
    Transition<
      EvTimer<CbTimerCountdownOnce, OrTimer>,
      StSelectDuvet,
      SUCCESS
    >
  > reactions;

  static void staticConfigure()
  {
    configure_orthogonal<OrTimer, CbTimerCountdownOnce>(3s);
  }

  void onEntry()
  {
    RCLCPP_INFO(getLogger(), "Replacing bed linen");
  }
};

// Select duvet
struct StSelectDuvet :
  smacc2::SmaccState<StSelectDuvet, SmHotelCleaning>
{
  using SmaccState::SmaccState;

  typedef mpl::list<
    Transition<
      EvTimer<CbTimerCountdownOnce, OrTimer>,
      StCleaningComplete,
      SUCCESS
    >
  > reactions;

  static void staticConfigure()
  {
    configure_orthogonal<OrTimer, CbTimerCountdownOnce>(2s);
  }

  void onEntry()
  {
    RCLCPP_INFO(getLogger(), "Selecting duvet according to season");
  }
};

// Successful completion
struct StCleaningComplete :
  smacc2::SmaccState<StCleaningComplete, SmHotelCleaning>
{
  using SmaccState::SmaccState;

  void onEntry()
  {
    RCLCPP_INFO(getLogger(), "Hotel room cleaning completed");
  }
};

// Failed completion
struct StCleaningFailed :
  smacc2::SmaccState<StCleaningFailed, SmHotelCleaning>
{
  using SmaccState::SmaccState;

  void onEntry()
  {
    RCLCPP_ERROR(getLogger(), "Bed cleaning failed: 3 attempts exhausted");
  }
};

}
