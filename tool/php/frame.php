<?php
require_once 'iteration.php';
require_once 'auto.php';
require_once 'distributed.php';
require_once 'w.php';

class frame
{
    /**状态 */
    private int $state;
    /**进度 */
    private int $progress;
    /**版本*/
    private int $versions;
    /**分布式 */
    public distributed $disperse;
    /**自动化 */
    private auto $auto;
    /**版本号文件 */
    private string $versionFile = './version';
    public function __construct(w $w)
    {
        echo '框架初始化' . PHP_EOL;
        $this->load();
        echo '注册分布式' . PHP_EOL;
        $this->disperse = new distributed($w->current_distributed_serial);
        /**生成状态 */
        $this->state = 0;
        $this->execute();
    }
    /**加载 */
    private function load()
    {
        /**加载版本号 */
        $this->versions = (int)file_get_contents($this->versionFile);
        echo '当前版本号 ' . $this->versions . PHP_EOL;
        /**加载自动化 */
        // $this->auto = new auto();
    }
    private function execute() {}
    /**迭代 */
    public function iterative() {}
    /**进行 */
    public function conduct()
    {
        /**向自动化内注入执行 */
        // $this->auto->inject();
    }
}
