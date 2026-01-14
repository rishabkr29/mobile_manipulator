#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from gazebo_msgs.srv import DeleteEntity
import time


class Deleter(Node):
    def __init__(self, entity_name='mobile_manipulator'):
        super().__init__('delete_entity_if_exists')
        self.entity_name = entity_name
        self.cli = self.create_client(DeleteEntity, '/delete_entity')

    def call(self, timeout=5.0):
        # Wait for service to become available
        start = time.time()
        while not self.cli.wait_for_service(timeout_sec=1.0):
            if (time.time() - start) > timeout:
                self.get_logger().info('DeleteEntity service not available after timeout')
                return False
        req = DeleteEntity.Request()
        req.name = self.entity_name
        try:
            future = self.cli.call_async(req)
            rclpy.spin_until_future_complete(self, future, timeout_sec=5.0)
            if future.result() is not None:
                self.get_logger().info(f"DeleteEntity response received for '{self.entity_name}'")
                return True
            else:
                self.get_logger().info(f"DeleteEntity call failed or entity did not exist: {future.exception()}")
                return False
        except Exception as e:
            self.get_logger().info(f"Exception calling DeleteEntity: {e}")
            return False


def main(args=None):
    rclpy.init(args=args)
    deleter = Deleter()
    succeeded = deleter.call(timeout=10.0)
    deleter.destroy_node()
    rclpy.shutdown()
    return 0 if succeeded else 1


if __name__ == '__main__':
    raise SystemExit(main())
