<?php
class distributed
{
    /**元数据 */
    private array $meta;
    /**运行 */
    /**计算 */
    /**计算 */
    /**序号 */
    /**数值 */
    private readonly int $serial;
    /**使用数值 */
    private array $value;
    /**集合 */
    private array $gather = [];
    /**分支 */
    private array $branch = [];
    public function __construct(int $serial)
    {
        $this->serial = $serial;
    }

    /**
     * int number 编号
     * int serial 序号
     * array runtime_data 运行时数据
     * array meta 节点元数据
     */
    public function setNode(int $number, int $serial, array $runtime_data, array $meta, ?callable $fun = null)
    {
        if (!is_null($fun)) {
            $fun($this);
        }
        $this->meta[$number][$serial] = $meta;
        $this->branch[$number] = ['pid' => $runtime_data];
        $this->value[$number] = [];
    }

    /**
     * 设置数据集
     */
    public function setGather(int $serial, array $data)
    {
        $this->gather[$serial] = $data;
    }

    /**
     * 添加数据集数据
     */
    public function addGatherData(int $serial, array $value)
    {
        if (!isset($this->gather[$serial])) {
            $this->gather[$serial] = [];
        }
        $this->gather[$serial][] = $value;
    }

    /**
     * 获取数据集内数据
     */
    public function getGather(int|bool $serial = false)
    {
        if (!is_bool($serial)) {
            return $this->gather[$serial];
        } else {
            return $this->gather;
        }
    }
}
