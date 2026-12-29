<?php
class response
{
    /**绑定的类 */
    private $bind;
    public function __construct()
    {
        // 关键：传入 DEBUG_BACKTRACE_PROVIDE_OBJECT，就能拿到调用方的对象实例
        $trace = debug_backtrace(DEBUG_BACKTRACE_PROVIDE_OBJECT, 2);

        // $trace[1]['object'] 就是执行 new Child() 那个类的当前实例 ($this)
        $this->bind = $trace[1]['object'];
        /**执行反向绑定 */
        $this->bind();
    }
    /**执行绑定 */
    private function bind()
    {
        $this->bind->response = $this;
        // var_dump($this->bind);
    }
}
