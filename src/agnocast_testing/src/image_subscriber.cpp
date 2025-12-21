#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <image_transport/image_transport.hpp>
#include <agnocast/agnocast.hpp>

class SingleImageSubscriber : public rclcpp::Node
{
public:
  SingleImageSubscriber()
  : Node("image_subscriber")
  {
    rclcpp::QoS qos_profile(5);
    qos_profile.reliability(rclcpp::ReliabilityPolicy::BestEffort);
    qos_profile.durability(rclcpp::DurabilityPolicy::Volatile);
    qos_profile.history(rclcpp::HistoryPolicy::KeepLast);

    rclcpp::CallbackGroup::SharedPtr group =
      create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);
    agnocast::SubscriptionOptions agnocast_options;
    agnocast_options.callback_group = group;

    agnocast_subscription_ = agnocast::create_subscription<sensor_msgs::msg::Image>(
      this, 
      "agnocast_image_topic", 
      qos_profile,
      std::bind(&SingleImageSubscriber::image_callback, this, std::placeholders::_1),agnocast_options
    );

    RCLCPP_INFO(this->get_logger(), "SingleImageSubscriber node created");
  }

private:
  void image_callback(agnocast::ipc_shared_ptr<sensor_msgs::msg::Image> msg)
  {
    volatile int sum = 0;
    for (int64_t i = 0; i < 1000000; ++i) {
      sum += i % 7;
    }
    (void)sum;

    RCLCPP_INFO(this->get_logger(),
                "Received image with size: %u x %u",
                msg->width,
                msg->height);
  }

  agnocast::Subscription<sensor_msgs::msg::Image>::SharedPtr agnocast_subscription_;

};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  agnocast::MultiThreadedAgnocastExecutor executor;
  auto node = std::make_shared<SingleImageSubscriber>();
  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
