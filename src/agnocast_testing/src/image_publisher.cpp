#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <agnocast/agnocast.hpp>

class ImagePublisher : public rclcpp::Node
{
public:
  ImagePublisher()
  : Node("image_publisher")
  {

    rclcpp::QoS qos_profile(5);
    qos_profile.reliability(rclcpp::ReliabilityPolicy::Reliable);
    qos_profile.durability(rclcpp::DurabilityPolicy::Volatile);
    qos_profile.history(rclcpp::HistoryPolicy::KeepLast);

    // Hardcoded image path
    const std::string image_path = "/home/hu/project/image/img1.jpg";

    // Load image once
    cv::Mat img = cv::imread(image_path, cv::IMREAD_COLOR);
    if (img.empty()) {
      RCLCPP_ERROR(this->get_logger(), "Failed to load image at %s", image_path.c_str());
      rclcpp::shutdown();
      return;
    }
    RCLCPP_INFO(this->get_logger(), "Loaded image: %dx%d", img.cols, img.rows);

    // Convert to ROS message once
    auto msg = cv_bridge::CvImage(std_msgs::msg::Header(), "bgr8", img).toImageMsg();
    image_msg_ = *msg;

    // publisher_ = this->create_publisher<sensor_msgs::msg::Image>("image_topic", qos_profile);
    agnocast_publisher_ = agnocast::create_publisher<sensor_msgs::msg::Image>(
      this, "agnocast_image_topic", qos_profile);
    

    timer_ = this->create_wall_timer(
      std::chrono::milliseconds(50),  // 20 Hz
      std::bind(&ImagePublisher::timer_callback, this)
    );
  }

private:
  void timer_callback(){
    auto loaned_message = agnocast_publisher_->borrow_loaned_message();

    loaned_message->header.stamp = this->get_clock()->now();
    loaned_message->height = image_msg_.height;
    loaned_message->width = image_msg_.width;
    loaned_message->encoding = image_msg_.encoding;
    loaned_message->is_bigendian = image_msg_.is_bigendian;
    loaned_message->step = image_msg_.step;
    // loaned_message->data = image_msg_.data;
    // for (size_t i = 0; i < image_msg_.data.size(); ++i) {
    //   loaned_message->data.push_back(image_msg_.data[i]);
    // }
    // loaned_message->data.assign(image_msg_.data.begin(), image_msg_.data.end());
    loaned_message->data = image_msg_.data;


    agnocast_publisher_->publish(std::move(loaned_message));
    RCLCPP_INFO(this->get_logger(), "Published image with size: %u x %u",
                image_msg_.width, image_msg_.height);
  }

  sensor_msgs::msg::Image image_msg_;
  agnocast::Publisher<sensor_msgs::msg::Image>::SharedPtr agnocast_publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  agnocast::SingleThreadedAgnocastExecutor executor(rclcpp::ExecutorOptions(), 1);
  auto node = std::make_shared<ImagePublisher>();
  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
