<?php
class response
{
    /**绑定的类 */
    private $bind;
    /**向内响应 */
    protected array $in = [];
    /**向外响应 */
    private array $out = [];
    public function __construct()
    {
        /**初始化自响应数据 */
        $this->in = ['self' => function () {}, 'yy' => function () {}];
        $this->out = ['self' => function () {}, 'yy' => function () {}];
        // 关键：传入 DEBUG_BACKTRACE_PROVIDE_OBJECT，就能拿到调用方的对象实例
        $trace = debug_backtrace(DEBUG_BACKTRACE_PROVIDE_OBJECT, 10);
        foreach ($trace as $index => $v) {
            if ($v['class'] === self::class) {
                continue;
            }
            if ($v['object'] === $this) {
                continue;
            }
            if (is_a(static::class, $v['class'], true)) {
                continue;
            }
            $this->bind = $trace[$index - 1]['object'];
            continue;
        }
        /**执行反向绑定 */
        $this->bind();
    }
    /**执行绑定 */
    public  function bind()
    {
        $className = static::class;
        $this->bind->$className = $this;
    }
    /**自响应 */
    public function selfIn(callable $fun)
    {
        $this->in['self'] = $fun;
    }
    public function selfOut(callable $fun)
    {
        $this->out['self'] = $fun;
    }
    /**元响应 */
    public function yyIn(callable $fun)
    {
        $this->in['yy'] = $fun;
    }
    public function yyOut(callable $fun)
    {
        $this->out['yy'] = $fun;
    }
    /**
     * 获取自响应类型
     */
    protected function getSType()
    {
        $trace = debug_backtrace(DEBUG_BACKTRACE_IGNORE_ARGS, 3)[2]['function'];
        if (str_contains($trace, 'self')) {
            return 'self';
        }
        if (str_contains($trace, 'yy')) {
            return 'yy';
        }
    }
}
