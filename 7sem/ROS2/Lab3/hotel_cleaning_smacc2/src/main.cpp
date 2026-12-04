#include <rclcpp/rclcpp.hpp>
#include <smacc2/smacc.hpp>
#include "hotel_cleaning_smacc2/sm_hotel_cleaning.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  smacc2::run<hotel_cleaning_smacc2::SmHotelCleaning>();
}
